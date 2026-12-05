#ifdef ARDUINO
#include <Arduino.h>
#include <math.h>
#else
#include <cstdio>
#include <stdexcept>
#include <cmath>
#endif
#include "irrigation_controller.h"

// ===== UTILITY FUNCTIONS =====
/**
 * @brief Linearly maps a floating-point value from one range to another.
 *
 * This function converts an input value from a specified input range
 * (inputStart to in_max) to its corresponding position within an output
 * range (out_min to out_max).
 *
 * Unlike integer-based mapping functions, this implementation supports
 * floating-point values, allowing it to be used with measurements and
 * calculations that require decimal precision.
 *
 * This function is used by the soil moisture calibration system to
 * convert raw sensor readings into a percentage (0–100%), using the
 * calibrated air and water reference values as the input range.
 *
 * The direction of the mapping is determined by the ordering of the
 * range endpoints. Reversing the output range allows the mapped result
 * to be inverted.
 * 
 * @param inputValue The input value to be mapped.
 * @param inputStart The lower or starting endpoint of the input range.
 * @param inputEnd     The upper or ending endpoint of the input range.
 * @param outputStart    The lower or starting endpoint of the output range.
 * @param outputEnd    The upper or ending endpoint of the output range.
 *
 * @return The corresponding floating-point value within the output range.
 *         Returns outputStart if the input range has zero width.
 */
float mapFloat(
    float inputValue,
    float inputStart,
    float inputEnd,
    float outputStart,
    float outputEnd
) {
  /*
  Investigate double-inverted range behavior Currently commented out
  because mapFloat does not support both input AND output ranges being
  inverted simultaneously.

  Expected:
  mapFloat(0, 100, 0, 1, 0) -> 1.0
  mapFloat(100, 100, 0, 1, 0) -> 0.0

  Actual:
  Returns inconsistent values (0.0 / 1.0)

  Reason:
  Current implementation assumes at most one inverted range.
  Double inversion leads to incorrect scaling.

  Potential fixes:

      Normalize ranges before mapping
      Explicitly document behavior as undefined
      Add guard logic for inversion cases

  REQUIRE(mapFloat(0, 100, 0, 1, 0) == Catch::Approx(1.0));
  REQUIRE(mapFloat(100, 100, 0, 1, 0) == Catch::Approx(0.0));
  */
  // Fix double inversion error
  // Check to make sure parameters are valid and mapFloat was called correctly
  // If params not called correctly, throw an error

  // Check for zero-width input range, throw an error if inputStart == inputEnd to avoid division by zero
  if (inputStart == inputEnd) {
    // Log error message
    #ifdef ARDUINO
      Serial.println("Error: mapFloat called with inputStart == inputEnd");
      return NAN;
    #else
      throw std::invalid_argument("mapFloat called with inputStart == inputEnd");
    #endif
  }

  return (inputValue - inputStart) * (outputEnd - outputStart) /
          (inputEnd - inputStart) + outputStart;
}

/**
 * @brief Clamps a floating-point value to a specified range.
 *
 * This function ensures that a given floating-point value remains within
 * the bounds defined by minVal and maxVal. If the value is less than minVal,
 * it is set to minVal. If the value is greater than maxVal, it is set to maxVal.
 *
 * @param value  The input value to be clamped.
 * @param minVal The minimum allowed value.
 * @param maxVal The maximum allowed value.
 *
 * @return The clamped floating-point value.
 */
float clamp(float value, float minVal, float maxVal) {
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}

// ===== CONFIGURATION =====
// Declare and initialize PlantSensor struct, including pins for pumps and capacitive soil moisture
// sensors, soil moisture percentages, and moisture levels checkInterval is an hour in milliseconds.
/*
Pins for future plant sensors:
Pump pins: 3, 4, 5
Soil Moisture Sensor pins: A1, A2, A3
AirValue, use 550 until calibrated
WaterValue, use 275 until calibrated

Values to try for initialization, but tune based on soil type, pump flow rate, and pot size
wateringDuration:   3 seconds
settlingDelay:      15 seconds
minPumpOffTime:     8–10 seconds
wateringCooldown:   1 hour
*/
/*
PlantRuntime plantRuntime = {
    0.0,            // soilMoisturePercentage
    0,            // moistureLevel
    0,              // lastCheckTime
    0,              // pumpStartTime
    0,              // lastWaterTime
    false           // pumpRunning
};
*/

// ===== PLANT SENSOR CREATION =====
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
// Function to toggle pump on or off based on plant soil moisture
void updatePlant(PlantSensor &plantSensor, unsigned long currentTime){
  // Settling delay
  if (plantSensor.runtime -> settling) {
    if (currentTime - plantSensor.runtime -> lastPumpStopTime <
        plantSensor.config -> settlingDelay) {
      return;
    }
    plantSensor.runtime -> settling = false;
  }

  // Maintain pump timing if running
  if (plantSensor.runtime -> pumpRunning) {
    if (!readMoisture(plantSensor)) {
      return;
    }
    runPump(plantSensor, currentTime);
    return;
  }

  // Only check moisture periodically
  if (currentTime - plantSensor.runtime -> lastCheckTime < plantSensor.config -> checkInterval) {
    return;
  }
  plantSensor.runtime -> lastCheckTime = currentTime;

  if (!readMoisture(plantSensor)) {
    return;
  }

  // Start watering if dry AND cooldown expired
  if (plantSensor.runtime -> soilMoisturePercentage <= plantSensor.config -> lowMoisture && cooldownExpired(plantSensor, currentTime) && pumpOffLongEnough(plantSensor, currentTime)) {
    runPump(plantSensor, currentTime);
  }
}

bool readMoisture(PlantSensor &plantSensor){
  plantSensor.runtime -> moistureLevel = plantSensor.hardware->readSensor(
                                            plantSensor.hardware->SoilMoistureSensorPin
                                          );
  #ifndef ARDUINO
  try {
  #endif
    plantSensor.runtime->soilMoisturePercentage = mapFloat(plantSensor.runtime->moistureLevel,
                                                           plantSensor.calibration->AirValue,
                                                           plantSensor.calibration->WaterValue,
                                                           0,
                                                           100
    );
  #ifndef ARDUINO
  } catch (const std::invalid_argument &error) {
    char msg[96];
    snprintf(msg, sizeof(msg), "Error mapping moisture: %s", error.what());
    plantSensor.hardware->log(msg);
    return false;
  }
  #endif

  #ifdef ARDUINO
  if (!isfinite(plantSensor.runtime->soilMoisturePercentage)) {
  #else
  if (!std::isfinite(plantSensor.runtime->soilMoisturePercentage)) {
  #endif
      // Handle invalid moisture reading
      plantSensor.hardware->log("Error: Invalid moisture reading (NaN or Inf)");
      return false;
  }

  plantSensor.runtime -> soilMoisturePercentage = clamp(plantSensor.runtime -> soilMoisturePercentage, 0.0f, 100.0f);
  char msg[96];
  snprintf(msg, sizeof(msg),
    "Raw moisture: %d. Moisture %%: %.2f",
    plantSensor.runtime->moistureLevel,
    (double)plantSensor.runtime->soilMoisturePercentage
  );
  plantSensor.hardware->log(msg);

  return true;
}

void runPump(PlantSensor &plantSensor, unsigned long currentTime){
  // Start watering if not already running
  if (!plantSensor.runtime -> pumpRunning) {
    plantSensor.hardware->writePump(
      plantSensor.hardware->PumpPin,
      HIGH
    );
    plantSensor.runtime -> pumpRunning = true;
    plantSensor.runtime -> pumpStartTime = currentTime;
    plantSensor.hardware->log("Pump ON");
    return;
  }

  // Stop if moisture high enough
  if (plantSensor.runtime -> soilMoisturePercentage >=
      plantSensor.config -> highMoisture) {

    plantSensor.hardware->writePump(
      plantSensor.hardware->PumpPin,
      LOW
    );
    plantSensor.runtime -> pumpRunning = false;
    plantSensor.runtime -> lastPumpStopTime = currentTime;
    plantSensor.runtime -> settling = true;
    plantSensor.runtime -> lastWaterTime = currentTime;

    plantSensor.hardware->log("Moisture threshold reached, pump OFF");
    return;
  }

  // Stop watering after burst
  if (currentTime - plantSensor.runtime -> pumpStartTime >= plantSensor.config -> wateringDuration) {
    
    plantSensor.hardware->writePump(
      plantSensor.hardware->PumpPin,
      LOW
    );
    plantSensor.runtime -> pumpRunning = false;
    plantSensor.runtime -> lastPumpStopTime = currentTime;
    plantSensor.runtime -> settling = true;
    plantSensor.runtime -> lastWaterTime = currentTime;

    plantSensor.hardware->log("Pump OFF");
  }
}

bool cooldownExpired(PlantSensor &plantSensor, unsigned long currentTime) {
  return currentTime - plantSensor.runtime -> lastWaterTime >= plantSensor.config -> wateringCooldown;
}

bool pumpOffLongEnough(PlantSensor &plant, unsigned long currentTime) {
  return currentTime - plant.runtime->lastPumpStopTime >=
         plant.config->minPumpOffTime;
}