#ifndef AWS_UTILITIES_SOIL_MOISTURE_H
#define AWS_UTILITIES_SOIL_MOISTURE_H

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

#endif
