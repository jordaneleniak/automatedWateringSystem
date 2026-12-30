/** @file irrigation_controller.cpp
 * @brief Implements plant runtime initialization and irrigation control.
 */

#ifdef ARDUINO
#include <Arduino.h>
#include <math.h>
#else
#include <cstdio>
#include <stdexcept>
#include <cmath>
#endif
#include "irrigation_controller.h"
#include "utilities.h"

/** @par Example configuration, calibration, and tuning notes
 * Declare and initialize PlantSensor data, including pump and sensor pins,
 * soil moisture percentages, and timing values. The initial note specified
 * checkInterval as one hour in milliseconds.
 *
 * The following notes retain suggested initial values and future pin assignments:
 *
 * Pins for future plant sensors:
 * - Pump pins: 3, 4, 5
 * - Soil Moisture Sensor pins: A1, A2, A3
 * - AirValue, use 550 until calibrated
 * - WaterValue, use 275 until calibrated
 *
 * Values to try for initialization, but tune based on soil type, pump flow rate,
 * and pot size:
 * - wateringDuration: 3 seconds
 * - settlingDelay: 15 seconds
 * - minPumpOffTime: 8–10 seconds
 * - wateringCooldown: 1 hour
 */

/** @par Example runtime initialization
 * @code
 * PlantRuntime plantRuntime = {
 *     0.0,    // soilMoisturePercentage
 *     0,      // moistureLevel
 *     0,      // lastCheckTime
 *     0,      // pumpStartTime
 *     0,      // lastWaterTime
 *     false   // pumpRunning
 * };
 * @endcode
 */

// ===== PLANT SENSOR CREATION =====
/** @brief Creates a runtime state with all fields initialized.
 * @return Runtime state with numeric values set to zero and flags set to false.
 */
PlantRuntime createRuntime() {
  PlantRuntime runtime;

  runtime.soilMoisturePercentage = 0.0;
  runtime.moistureLevel = 0;
  runtime.lastCheckTime = 0;
  runtime.pumpStartTime = 0;
  runtime.lastWaterTime = 0;
  runtime.pumpRunning = false;
  runtime.lastPumpStopTime = 0;
  runtime.settling = false;

  // runtime.state = IDLE;

  return runtime;
}

/** @brief Creates a plant handle that references its hardware and state.
 *
 * The supplied objects remain caller-owned and must outlive the returned handle.
 *
 * @param hardware Hardware pins and callbacks.
 * @param calibration Sensor calibration readings.
 * @param config Moisture thresholds and timing configuration.
 * @param runtime Mutable state for the plant.
 * @return Plant handle referencing the supplied objects.
 */
PlantSensor createPlant(
  PlantHardware *hardware,
  SensorCalibration *calibration,
  PlantConfig *config,
  PlantRuntime *runtime
) {
  PlantSensor plant;

  plant.hardware = hardware;
  plant.calibration = calibration;
  plant.config = config;
  plant.runtime = runtime;

  return plant;
}

// ===== LOGIC FUNCTIONS =====
/** @brief Advances irrigation control for one plant.
 *
 * Waits for any settling delay, services a running pump, and otherwise checks
 * the configured interval and start conditions using the moisture percentage
 * already stored in the runtime state. It does not read the sensor itself.
 *
 * @param plantSensor Plant hardware, configuration, calibration, and runtime.
 * @param currentTime Current time in milliseconds.
 */
void updatePlant(PlantSensor &plantSensor, unsigned long currentTime){
  // Wait for the soil to settle after the pump stops.
  if (plantSensor.runtime -> settling) {
    // Keep waiting until the settling delay expires.
    if (currentTime - plantSensor.runtime -> lastPumpStopTime < plantSensor.config -> settlingDelay) {
      return;
    }
    
    // Resume moisture checks after settling.
    plantSensor.runtime -> settling = false;
  }

  // Continue the active pump cycle and check its stop conditions.
  if (plantSensor.runtime -> pumpRunning) {
    runPump(plantSensor, currentTime);
    return;
  }

  // Check moisture control only after the configured interval has elapsed.
  if (currentTime - plantSensor.runtime -> lastCheckTime < plantSensor.config -> checkInterval) {
    return;
  }

  // Start the next check interval.
  plantSensor.runtime -> lastCheckTime = currentTime;

  // Start watering only when moisture is low and both pump timing restrictions have expired.
  if (plantSensor.runtime -> soilMoisturePercentage <= plantSensor.config -> lowMoisture && cooldownExpired(plantSensor, currentTime) && pumpOffLongEnough(plantSensor, currentTime)) {
    runPump(plantSensor, currentTime);
  }

  return;
}

/** @brief Reads a raw sensor value and updates the stored moisture percentage.
 * @param plantSensor Plant hardware, calibration, and runtime.
 */
void readMoisture(PlantSensor &plantSensor){
  // Read the raw value through the hardware callback.
  plantSensor.runtime -> moistureLevel = plantSensor.hardware->readSensor(plantSensor.hardware->SoilMoistureSensorPin);
  
  // Calculate the percentage from the raw reading and this sensor's calibration values.
  plantSensor.runtime->soilMoisturePercentage = AWS::Utilities::SoilMoisture::calculateMoisturePercentage(
    plantSensor.runtime->moistureLevel, plantSensor.calibration->AirValue, plantSensor.calibration->WaterValue);

  return;
}

/** @brief Starts or stops the pump based on current moisture and elapsed run time.
 *
 * Starts the pump if it is off. While running, stops it when the high-moisture
 * threshold is reached or the watering duration expires. Stop events update
 * the runtime timestamps and enable the settling delay.
 *
 * @param plantSensor Plant hardware, configuration, and runtime.
 * @param currentTime Current time in milliseconds.
 */
void runPump(PlantSensor &plantSensor, unsigned long currentTime){
  // Start the pump if it is off, record the start time, and log the state change.
  if (!plantSensor.runtime -> pumpRunning) {
    // Set the pump output high to begin watering.
    plantSensor.hardware->writePump(plantSensor.hardware->PumpPin, HIGH);

    // Mark the pump as running.
    plantSensor.runtime -> pumpRunning = true;

    // Record when this pump run began.
    plantSensor.runtime -> pumpStartTime = currentTime;

    // Report the state change.
    plantSensor.hardware->log("Pump ON");

    return;
  }

  // Stop the pump when the high-moisture threshold is reached, then record the stop 
  // and watering times and begin the settling delay.
  if (plantSensor.runtime -> soilMoisturePercentage >= plantSensor.config -> highMoisture) {
    // Stop the pump because the high-moisture threshold has been reached.
    plantSensor.hardware->writePump(plantSensor.hardware->PumpPin, LOW);

    // Record the stopped state and timestamps for cooldown and settling checks.
    plantSensor.runtime -> pumpRunning = false;

    // Record the pump stop time.
    plantSensor.runtime -> lastPumpStopTime = currentTime;
    
    // Wait for the configured settling delay before checking moisture again.
    plantSensor.runtime -> settling = true;

    // Record the watering event time.
    plantSensor.runtime -> lastWaterTime = currentTime;

    // Report why the pump stopped.
    plantSensor.hardware->log("Moisture threshold reached, pump OFF");

    return;
  }

  // Stop the pump when the watering duration expires, then record the stop and
  // watering times and begin the settling delay.
  if (currentTime - plantSensor.runtime -> pumpStartTime >= plantSensor.config -> wateringDuration) {
    // Stop the pump because the watering duration has expired.
    plantSensor.hardware->writePump(plantSensor.hardware->PumpPin, LOW);

    // Record the stopped state and timestamps for cooldown and settling checks.
    plantSensor.runtime -> pumpRunning = false;

    // Record the pump stop time.
    plantSensor.runtime -> lastPumpStopTime = currentTime;

    // Wait for the configured settling delay before checking moisture again.
    plantSensor.runtime -> settling = true;

    // Record the watering event time.
    plantSensor.runtime -> lastWaterTime = currentTime;

    // Report that the watering duration expired.
    plantSensor.hardware->log("Pump OFF");
  }

  return;
}

/** @brief Checks whether the configured cooldown has elapsed since watering.
 * @param plantSensor Plant configuration and runtime.
 * @param currentTime Current time in milliseconds.
 * @return True if the elapsed time meets or exceeds the watering cooldown.
 */
bool cooldownExpired(PlantSensor &plantSensor, unsigned long currentTime) {
  // Return the compared elapsed time since watering with the configured cooldown.
  return currentTime - plantSensor.runtime -> lastWaterTime >= plantSensor.config -> wateringCooldown;
}

/** @brief Checks whether the pump has been off for the configured minimum time.
 * @param plant Plant configuration and runtime.
 * @param currentTime Current time in milliseconds.
 * @return True if the elapsed time meets or exceeds the minimum pump-off time.
 */
bool pumpOffLongEnough(PlantSensor &plant, unsigned long currentTime) {
  // Return the compared elapsed pump-off time with the configured minimum rest period.
  return currentTime - plant.runtime->lastPumpStopTime >= plant.config->minPumpOffTime;
}