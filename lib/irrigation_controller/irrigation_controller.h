/** @file irrigation_controller.h
 * @brief Data structures and functions for controlling plant irrigation.
 */

#ifndef IRRIGATION_CONTROLLER_H
#define IRRIGATION_CONTROLLER_H

// ===== TYPEDEFS =====
/** @brief Reads a raw sensor value from a hardware pin.
 * @param pin Hardware pin connected to the sensor.
 * @return Raw sensor reading.
 */
typedef int (*ReadSensorFunc)(int pin);

/** @brief Writes a control value to the pump hardware.
 * @param pin Hardware pin connected to the pump control input.
 * @param value Output value to write.
 */
typedef void (*WritePumpFunc)(int pin, int value);

/** @brief Receives a status or diagnostic message.
 * @param message Null-terminated message to log.
 */
typedef void (*LogFunc)(const char* message);

// ===== STRUCTS =====
/** @brief Hardware pins and callbacks used to control one plant's hardware.
 *
 * Includes the pump pin, soil moisture sensor pin, and function pointers for reading 
 * the sensor, writing to the pump, and logging messages.
 * 
 * The callbacks isolate controller logic from MCU-specific APIs.
 */
struct PlantHardware {
  const int PumpPin;                ///< Pin used to control the water pump.
  const int SoilMoistureSensorPin;  ///< Pin used to read the soil moisture sensor.            

  ReadSensorFunc readSensor;  ///< Callback that reads the raw sensor value.
  WritePumpFunc writePump;    ///< Callback that writes the pump control output.
  LogFunc log;                ///< Callback that receives status and diagnostic messages.
};

/** @brief Dry and wet reference readings for a soil moisture sensor. */
struct SensorCalibration {
  const int AirValue;     ///< Dry-soil calibration reading, typically measured in completely dry soil.
  const int WaterValue;   ///< Wet-soil calibration reading, typically measured in saturated soil.
};

/** @brief Moisture thresholds and timing configuration for one plant.
 *
 * All timing values are expressed in milliseconds.
 */
struct PlantConfig {
  const int lowMoisture;    ///< Start watering at or below this moisture percentage.
  const int highMoisture;   ///< Stop watering at or above this moisture percentage.

  // All timing configuration values are in milliseconds.
  const unsigned long checkInterval;      ///< Minimum interval between moisture-control checks.
  const unsigned long wateringDuration;   ///< Maximum duration of one pump run.
  const unsigned long wateringCooldown;   ///< Minimum time between watering events.

  const unsigned long minPumpOffTime;   ///< Minimum time the pump must remain off before restarting.
  const unsigned long settlingDelay;    ///< Delay after pumping before moisture is checked again.
};

/** @brief Mutable moisture, timing, and pump state for one plant. */
struct PlantRuntime {
  float soilMoisturePercentage;   ///< Most recently calculated moisture percentage.
  int moistureLevel;              ///< Most recently read raw sensor value.

  // Millisecond timestamps used to measure elapsed intervals.
  unsigned long lastCheckTime;    ///< Time of the last control check, in milliseconds.
  unsigned long pumpStartTime;    ///< Time the current pump run began, in milliseconds.
  unsigned long lastWaterTime;    ///< Time of the last watering event, in milliseconds.

  bool pumpRunning;               ///< True while the pump is operating.

  unsigned long lastPumpStopTime;   ///< Time the pump most recently stopped, in milliseconds.
  bool settling;                    ///< True while waiting for moisture to settle after pumping.
};

/** @brief Groups the data and hardware interfaces for one plant.
 *
 * The pointers are non-owning; the pointed-to objects must outlive this object
 * and any controller operations that use it.
 */
struct PlantSensor {
  PlantHardware *hardware;          ///< Hardware pins and callbacks.
  SensorCalibration *calibration;   ///< Sensor calibration readings.
  PlantConfig *config;              ///< Moisture thresholds and timing values.
  PlantRuntime *runtime;            ///< Mutable state for this plant.
};

// ===== LOGIC FUNCTIONS =====
/** @brief Updates one plant's pump state using its current runtime reading.
 *
 * Handles settling, check intervals, cooldown, minimum off-time, and moisture
 * thresholds. This function does not read the sensor; call readMoisture()
 * separately when a fresh reading is required.
 *
 * @param plantSensor Plant data and hardware callbacks.
 * @param currentTime Current time in milliseconds.
 */
void updatePlant(PlantSensor &plantSensor, unsigned long currentTime);

/** @brief Reads and stores a sensor value and its calculated moisture percentage.
 * @param plantSensor Plant data, calibration, and sensor callback.
 */
void readMoisture(PlantSensor &plantSensor);

/** @brief Starts or stops the pump according to the current plant state.
 *
 * Starts the pump when it is off. When running, stops it if the high-moisture
 * threshold is reached or the configured watering duration expires.
 *
 * @param plantSensor Plant data and hardware callbacks.
 * @param currentTime Current time in milliseconds.
 */
void runPump(PlantSensor &plantSensor, unsigned long currentTime);

/** @brief Checks whether the watering cooldown has elapsed.
 * @param plantSensor Plant configuration and runtime state.
 * @param currentTime Current time in milliseconds.
 * @return True if the configured cooldown has elapsed since the last watering event.
 */
bool cooldownExpired(PlantSensor &plantSensor, unsigned long currentTime);

/** @brief Checks whether the pump has been off for its minimum rest period.
 * @param plant Plant configuration and runtime state.
 * @param currentTime Current time in milliseconds.
 * @return True if the configured minimum pump-off time has elapsed.
 */
bool pumpOffLongEnough(PlantSensor &plant, unsigned long currentTime);

// ===== CREATION FUNCTIONS =====
/** @brief Creates a runtime state initialized to zero and false values.
 * @return Initialized runtime state.
 */
PlantRuntime createRuntime(); 

/** @brief Creates a plant handle containing pointers to its data and hardware.
 *
 * The plant does not take ownership of the supplied objects.
 *
 * @param hardware Hardware pins and callbacks.
 * @param calibration Dry and wet sensor reference readings.
 * @param config Moisture thresholds and timing configuration.
 * @param runtime Mutable state for the plant.
 * @return A plant handle referencing the supplied objects.
 */
PlantSensor createPlant(
    PlantHardware *hardware,
    SensorCalibration *calibration,
    PlantConfig *config,
    PlantRuntime *runtime
);

// ===== UTILITIES =====
// For documentation, see utilities.h
namespace AWS {
    namespace Utilities {
        class SoilMoisture {
        public:
            static float calculateMoisturePercentage(
                int sensorValue,
                int dryValue,
                int wetValue
            );
        };
    }
}

// ===== ARDUINO COMPATIBILITY =====
// Define HIGH and LOW for non-Arduino environments to maintain compatibility with Arduino-style digital writes.
#ifndef ARDUINO
/** @brief Arduino-compatible output value meaning pump on in native tests. */
#define HIGH 1
/** @brief Arduino-compatible output value meaning pump off in native tests. */
#define LOW 0
#endif

#endif