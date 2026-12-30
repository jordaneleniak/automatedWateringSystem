#ifndef AWS_UTILITIES_SOIL_MOISTURE_H
#define AWS_UTILITIES_SOIL_MOISTURE_H

// ===== UTILITIES =====
// Namespace for utility functions related to soil moisture calculations.
namespace AWS {
    // Namespace for utility functions related to soil moisture calculations.
    namespace Utilities {

        // Stateless calculation; each reading supplies its own calibration values.
        class SoilMoisture {
        public:
            // Calculates the moisture percentage based on sensor value and calibration values.
            static float calculateMoisturePercentage(
                int sensorValue,
                int dryValue,
                int wetValue
            );
        };

    }
}

#endif
