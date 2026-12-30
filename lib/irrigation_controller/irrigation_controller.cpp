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
    0.0,    // soilMoisturePercentage
    0,      // moistureLevel
    0,      // lastCheckTime
    0,      // pumpStartTime
    0,      // lastWaterTime
    false   // pumpRunning
};
*/

// ===== PLANT SENSOR CREATION =====
// Create a PlantRuntime instance for plant 1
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

// Create a PlantSensor instance for a plant with the provided hardware, calibration, configuration, and runtime data.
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
  // If the pump has just stopped, wait for the settling delay before checking moisture again.
  if (plantSensor.runtime -> settling) {
    // If the settling delay has not yet expired, return early without checking moisture.
    if (currentTime - plantSensor.runtime -> lastPumpStopTime <
        plantSensor.config -> settlingDelay) {
      return;
    }
    
    // If the settling delay has expired, clear the settling flag and continue to check moisture.
    plantSensor.runtime -> settling = false;
  }

  // If the pump is currently running, call runPump to maintain its timing and check if it should be stopped.
  if (plantSensor.runtime -> pumpRunning) {
    runPump(plantSensor, currentTime);
    return;
  }

  /*
  Only check moisture periodically. If the check interval has not yet expired since the last check, 
  return early without checking moisture.
  */
  if (currentTime - plantSensor.runtime -> lastCheckTime < plantSensor.config -> checkInterval) {
    return;
  }
  // Update the last check time to the current time before checking moisture.
  plantSensor.runtime -> lastCheckTime = currentTime;

  /*
  If the soil moisture percentage is at or below the low moisture threshold, and both the watering 
  cooldown and minimum pump off time have expired, call runPump to start watering.  
  */
  if (plantSensor.runtime -> soilMoisturePercentage <= plantSensor.config -> lowMoisture && cooldownExpired(plantSensor, currentTime) && pumpOffLongEnough(plantSensor, currentTime)) {
    runPump(plantSensor, currentTime);
  }

  return;
}

void readMoisture(PlantSensor &plantSensor){
  // Read the raw sensor value from the soil moisture sensor pin using the provided readSensor callback function.
  plantSensor.runtime -> moistureLevel = plantSensor.hardware->readSensor(plantSensor.hardware->SoilMoistureSensorPin);
  /*
  Calculate the soil moisture percentage based on the raw sensor value and the calibration values 
  using the calculateMoisturePercentage function.
  */
  plantSensor.runtime->soilMoisturePercentage = AWS::Utilities::SoilMoisture::calculateMoisturePercentage(
    plantSensor.runtime->moistureLevel, plantSensor.calibration->AirValue, plantSensor.calibration->WaterValue);

  return;
}

void runPump(PlantSensor &plantSensor, unsigned long currentTime){
  /*
  If the pump is not currently running, call the writePump callback function to turn on the 
  pump, update the runtime state to indicate that the pump is running, and record the pump start 
  time. Log a message indicating that the pump has been turned on.
  */
  if (!plantSensor.runtime -> pumpRunning) {
    plantSensor.hardware->writePump(
      plantSensor.hardware->PumpPin,
      HIGH
    );

    // Update the runtime state to indicate that the pump is running and record the pump start time.
    plantSensor.runtime -> pumpRunning = true;
    // Record the pump start time to the current time.
    plantSensor.runtime -> pumpStartTime = currentTime;
    // Log a message indicating that the pump has been turned on.
    plantSensor.hardware->log("Pump ON");

    return;
  }

  /*
  If the soil moisture percentage has reached or exceeded the high moisture threshold, call 
  the writePump callback function to turn off the pump, update the runtime state to indicate 
  that the pump is no longer running, record the last pump stop time and last water time, set 
  the settling flag to true, and log a message indicating that the moisture threshold has been 
  reached and the pump has been turned off.
  */
  if (plantSensor.runtime -> soilMoisturePercentage >=
      plantSensor.config -> highMoisture) {
    plantSensor.hardware->writePump(
      plantSensor.hardware->PumpPin,
      LOW
    );

    /*
    Update the runtime state to indicate that the pump is no longer running, record the last pump 
    stop time and last water time, set the settling flag to true, and log a message indicating that 
    the moisture threshold has been reached and the pump has been turned off.
    */
    plantSensor.runtime -> pumpRunning = false;
    // Record the last pump stop time to the current time.
    plantSensor.runtime -> lastPumpStopTime = currentTime;
    /*
    Set the settling flag to true to indicate that the pump has just stopped and the system should 
    wait for the settling delay before checking moisture again.
    */
    plantSensor.runtime -> settling = true;
    // Record the last water time to the current time.
    plantSensor.runtime -> lastWaterTime = currentTime;
    // Log a message indicating that the moisture threshold has been reached and the pump has been turned off.
    plantSensor.hardware->log("Moisture threshold reached, pump OFF");

    return;
  }

  // Stop watering after burst
  /*
  If the pump has been running for longer than the configured watering duration, call the writePump callback 
  function to turn off the pump, update the runtime state to indicate that the pump is no longer running, record 
  the last pump stop time and last water time, set the settling flag to true, and log a message indicating that 
  the watering duration has expired and the pump has been turned off.
  */
  if (currentTime - plantSensor.runtime -> pumpStartTime >= plantSensor.config -> wateringDuration) {
    
    plantSensor.hardware->writePump(
      plantSensor.hardware->PumpPin,
      LOW
    );

    /*
    Update the runtime state to indicate that the pump is no longer running, record the last pump stop time 
    and last water time, set the settling flag to true, and log a message indicating that the watering duration 
    has expired and the pump has been turned off.
    */
    plantSensor.runtime -> pumpRunning = false;
    // Record the last pump stop time to the current time.
    plantSensor.runtime -> lastPumpStopTime = currentTime;
    /*
    Set the settling flag to true to indicate that the pump has just stopped and the system should 
    wait for the settling delay before checking moisture again.
    */
    plantSensor.runtime -> settling = true;
    // Record the last water time to the current time.
    plantSensor.runtime -> lastWaterTime = currentTime;
    // Log a message indicating that the watering duration has expired and the pump has been turned off.
    plantSensor.hardware->log("Pump OFF");
  }

  return;
}

bool cooldownExpired(PlantSensor &plantSensor, unsigned long currentTime) {
  /*
  If the time elapsed since the last watering event is greater than or equal to the configured watering 
  cooldown, return true to indicate that the cooldown has expired; otherwise, return false.
  */
  return currentTime - plantSensor.runtime -> lastWaterTime >= plantSensor.config -> wateringCooldown;
}

bool pumpOffLongEnough(PlantSensor &plant, unsigned long currentTime) {
  /*
  If the time elapsed since the last pump stop event is greater than or equal to the configured minimum 
  pump off time, return true to indicate that the pump has been off long enough; otherwise, return false.
  */
  return currentTime - plant.runtime->lastPumpStopTime >=
         plant.config->minPumpOffTime;
}