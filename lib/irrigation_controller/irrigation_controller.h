#ifndef IRRIGATION_CONTROLLER_H
#define IRRIGATION_CONTROLLER_H

// ===== TYPEDEFS =====
typedef int (*ReadSensorFunc)(int pin);             // Returns the raw reading from a sensor pin.
typedef void (*WritePumpFunc)(int pin, int value);  // Sets the pump control output.
typedef void (*LogFunc)(const char* message);       // Receives status and diagnostic messages.

// ===== STRUCTS =====
// PlantHardware struct holds the hardware configuration for a plant, including the pump pin, soil moisture sensor pin, and function pointers for reading the sensor, writing to the pump, and logging messages.
struct PlantHardware {
  const int PumpPin;                // The pin number for controlling the water pump.
  const int SoilMoistureSensorPin;  // The pin number for reading the soil moisture sensor.

  // Hardware-specific callbacks keep controller logic independent of MCU APIs.
  ReadSensorFunc readSensor;  // Function pointer to read the raw sensor value from the soil moisture sensor pin.
  WritePumpFunc writePump;    // Function pointer to control the water pump output.
  LogFunc log;                // Function pointer to log status and diagnostic messages.
};

// SensorCalibration struct holds the calibration values for a soil moisture sensor, including the air value (dry soil) and water value (wet soil).
struct SensorCalibration {
  const int AirValue;     // The calibration value representing dry soil (typically the sensor reading when the soil is completely dry).
  const int WaterValue;   // The calibration value representing wet soil (typically the sensor reading when the soil is completely saturated).
};

// PlantConfig struct holds the configuration values for a plant, including the low and high moisture thresholds, check interval, watering duration, watering cooldown, minimum pump off time, and settling delay.
struct PlantConfig {
  const int lowMoisture;    // Start watering at or below this percentage.
  const int highMoisture;   // Stop watering at or above this percentage.

  // All timing configuration values are in milliseconds.
  const unsigned long checkInterval;      // How often to check moisture, in milliseconds.
  const unsigned long wateringDuration;   // How long to run the pump when watering, in milliseconds.
  const unsigned long wateringCooldown;   // How long to wait after watering before allowing another watering event, in milliseconds.

  const unsigned long minPumpOffTime;   // Minimum time the pump must be off before it can be turned on again, in milliseconds.
  const unsigned long settlingDelay;    // Time to wait after the pump stops before checking moisture again, in milliseconds.
};

// PlantRuntime struct holds the runtime state for a plant, including the soil moisture percentage, raw moisture level, timestamps for the last check, pump start, and last watering event, as well as flags for whether the pump is running and whether the system is in a settling state.
struct PlantRuntime {
  float soilMoisturePercentage;   // The calculated soil moisture percentage based on the raw sensor value and calibration values.
  int moistureLevel;              // The raw sensor value read from the soil moisture sensor.

  // Millisecond timestamps used to measure elapsed intervals.
  unsigned long lastCheckTime;  // The timestamp of the last moisture check, in milliseconds.
  unsigned long pumpStartTime;  // The timestamp of when the pump was last started, in milliseconds.
  unsigned long lastWaterTime;  // The timestamp of the last watering event, in milliseconds.

  bool pumpRunning; // Flag indicating whether the pump is currently running.

  unsigned long lastPumpStopTime;   // The timestamp of when the pump was last stopped, in milliseconds.
  bool settling;                    // Flag indicating whether the system is in a settling state after the pump has stopped, waiting for the settling delay before checking moisture again.
};

// PlantSensor struct holds pointers to the hardware configuration, calibration values, configuration values, and runtime state for a plant.
struct PlantSensor {
  // These pointers refer to externally owned configuration and runtime data.
  PlantHardware *hardware;          // Pointer to the hardware configuration for the plant.
  SensorCalibration *calibration;   // Pointer to the calibration values for the soil moisture sensor.
  PlantConfig *config;              // Pointer to the configuration values for the plant.
  PlantRuntime *runtime;            // Pointer to the runtime state for the plant.
};

// ===== LOGIC FUNCTIONS =====
void updatePlant(PlantSensor &plantSensor, unsigned long currentTime);      // Function to toggle the pump on or off based on the plant's soil moisture level and configuration.
void readMoisture(PlantSensor &plantSensor);                                // Function to read the soil moisture level from the sensor and calculate the corresponding moisture percentage based on calibration values.
void runPump(PlantSensor &plantSensor, unsigned long currentTime);          // Function to control the pump based on the plant's soil moisture level, configuration, and runtime state, including starting and stopping the pump as needed.
bool cooldownExpired(PlantSensor &plantSensor, unsigned long currentTime);  // Function to check if the watering cooldown period has expired since the last watering event, based on the plant's configuration and runtime state.
bool pumpOffLongEnough(PlantSensor &plant, unsigned long currentTime);      // Function to check if the pump has been off for at least the minimum required time before it can be turned on again, based on the plant's configuration and runtime state.

// ===== CREATION FUNCTIONS =====
PlantRuntime createRuntime(); // Function to create and initialize a PlantRuntime instance with default values for soil moisture percentage, moisture level, timestamps, and flags.

// Function to create and initialize a PlantSensor instance with the provided hardware configuration, calibration values, configuration values, and runtime state.
PlantSensor createPlant(
    PlantHardware *hardware,
    SensorCalibration *calibration,
    PlantConfig *config,
    PlantRuntime *runtime
);

// ===== UTILITIES =====
// Namespace for utility functions related to soil moisture calculations.
namespace AWS {
    // Namespace for utility functions related to soil moisture calculations.
    namespace Utilities {
        // Stateless calculation; each reading supplies its own calibration values.
        class SoilMoisture {
        public:
            // Calculates the moisture percentage based on sensor value and calibration values.
            // Returns a float representing the moisture percentage, where 0% is dry and 100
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
#define HIGH 1
#define LOW 0
#endif

#endif