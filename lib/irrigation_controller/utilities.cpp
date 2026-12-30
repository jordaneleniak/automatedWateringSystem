/** @file utilities.cpp
 * @brief Implements the soil-moisture calculation declared in utilities.h.
 */

#include "utilities.h"

#include <stdexcept>
#include <cmath>

namespace AWS {
    namespace Utilities {
        /**
         * @brief Calculates the moisture percentage based on sensor value and calibration values.
         *
         * This function takes the raw sensor value from the soil moisture sensor and maps it to a
         * percentage based on the provided dry and wet calibration values. The resulting percentage
         * indicates how wet or dry the soil is, with 0% representing completely dry soil and 100%
         * representing completely saturated soil.
         *
         * If the sensor is not calibrated, falls out of calibration range, or experiences calibration
         * drift, then the function will return a value outside the range of 0% to 100%. This can be
         * used to detect issues with the sensor or calibration. The function will log warnings if the
         * sensor value is outside the calibration range. If the dry and wet values are the same, which
         * would result in a divide by zero error, the system will also log an error. It will also include
         * error handling for such cases.
         *
         * @param sensorValue The raw sensor value read from the soil moisture sensor.
         * @param dryValue The calibration value representing dry soil (typically the sensor reading when the soil is completely dry).
         * @param wetValue The calibration value representing wet soil (typically the sensor reading when the soil is completely saturated).
         * @return float The calculated moisture percentage, where 0% represents dry soil and 100% represents wet soil.
         */
        float SoilMoisture::calculateMoisturePercentage(
            int sensorValue,
            int dryValue,
            int wetValue
        ) {
            // Prevent division by zero for equal calibration endpoints.
            if (dryValue == wetValue) {
                #ifdef ARDUINO
                // TODO: Log an error that the dry and wet values are the same, resulting in a divide by zero error. Handle divide by zero error.
                #else
                // TODO: Log an error that the dry and wet values are the same, resulting in a divide by zero error. Handle divide by zero error.
                #endif
                // Avoid calculating with a zero-width calibration range by returning an invalid percentage to indicate an error.
                return -420.69f; ///< Temporary error sentinel.
            }

            // Convert sensorValue, dryValue, and wetValue to float for accurate calculations
            const float sensor = static_cast<float>(sensorValue);
            const float dry = static_cast<float>(dryValue);
            const float wet = static_cast<float>(wetValue);

            // Determine the minimum and maximum values for the calibration range
            const int rangeMin = dryValue < wetValue ? dryValue : wetValue;
            const int rangeMax = dryValue > wetValue ? dryValue : wetValue;

            // Check if the sensor value is outside the calibration range and log warnings accordingly
            if (sensorValue < rangeMin) {
                #ifdef ARDUINO
                // TODO: Log a warning that the sensor value is below the calibration range.
                #else
                // TODO: Log a warning that the sensor value is below the calibration range.
                #endif
            } else if (sensorValue > rangeMax) {
                #ifdef ARDUINO
                // TODO: Log a warning that the sensor value is above the calibration range.
                #else
                // TODO: Log a warning that the sensor value is above the calibration range.
                #endif
            }

            // Map the sensor value to a percentage based on the calibration range and return the result
            return ((sensor - static_cast<float>(rangeMin)) / (static_cast<float>(rangeMax) - static_cast<float>(rangeMin))) * 100.0f;
        }
    };
}
