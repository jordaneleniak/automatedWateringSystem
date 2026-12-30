/** @file utilities.h
 * @brief Public utility APIs for the irrigation controller.
 */

#ifndef AWS_UTILITIES_SOIL_MOISTURE_H
#define AWS_UTILITIES_SOIL_MOISTURE_H

// ===== UTILITIES =====
namespace AWS {
    /** @brief Utility APIs for the Automated Watering System library. */
    namespace Utilities {

        /** @brief Stateless soil-moisture percentage calculations. */
        class SoilMoisture {
        public:
            /** @brief Calculates a percentage from a sensor reading and calibration readings.
             *
             * The calibration readings are treated as numeric range endpoints: the
             * lower endpoint maps to 0% and the higher endpoint maps to 100%.
             * Readings outside that range are extrapolated and may produce values
             * below 0% or above 100%.
             *
             * @param sensorValue Raw sensor reading.
             * @param dryValue Calibration reading for dry soil.
             * @param wetValue Calibration reading for wet soil.
             * @return Calculated percentage, or the temporary -420.69f sentinel when the calibration readings are equal.
             * @note Formal error reporting for equal calibration readings is not implemented yet.
             */
            static float calculateMoisturePercentage(
                int sensorValue,
                int dryValue,
                int wetValue
            );
        };

    }
}

#endif
