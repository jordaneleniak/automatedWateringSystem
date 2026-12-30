#include <catch_amalgamated.hpp>
#include "utilities.h"

// Unit tests for math functions
// To run these test, run
// pio run -t test
// pio run -t test -e test

// Reversing the calibration arguments preserves the same numeric mapping.

// Test for condition when dryValue == wetValue, which should return -420.69f to indicate an error.
// Note 1: -420.69f is a temporary sentinel value
// Note 2: Net yet implemented is the logging and error handling systems
TEST_CASE("calculateMoisturePercentage when dryValue == wetValue", "[calculateMoisturePercentage]") {
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(42, 0, 0) == Catch::Approx(-420.69f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(69, 100, 100) == Catch::Approx(-420.69f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(420, 275, 275) == Catch::Approx(-420.69f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(256, 550, 550) == Catch::Approx(-420.69f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(360, 271, 271) == Catch::Approx(-420.69f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(512, 564, 564) == Catch::Approx(-420.69f));
}

// Test for condition when sensorValue is below the minimum range value (sensorValue < rangeMin), which should return a negative percentage indicating that the sensor value is below the calibration range.
// Note 1: The expected values are calculated based on the formula used in the calculateMoisture
// Note 2: Not yet implemented is the logging of a warning when the sensor value is below the calibration range. This will be added in a future update.
TEST_CASE("calculateMoisturePercentage with sensor value below minimum range value (sensorValue < rangeMin)", "[calculateMoisturePercentage]") {
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(-1, 0, 100) == Catch::Approx(-1.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(-1, 100, 0) == Catch::Approx(-1.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(271, 275, 550) == Catch::Approx(-1.454545497894287109375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(271, 550, 275) == Catch::Approx(-1.454545497894287109375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(256, 271, 564) == Catch::Approx(-5.119453907012939453125f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(256, 564, 271) == Catch::Approx(-5.119453907012939453125f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1085, 1100, 2200) == Catch::Approx(-1.36363637447357177734375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1085, 2200, 1100) == Catch::Approx(-1.36363637447357177734375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1000, 1085, 2258) == Catch::Approx(-7.24637699127197265625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1000, 2258, 1085) == Catch::Approx(-7.24637699127197265625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(-42, 0, 1023) == Catch::Approx(-4.105571746826171875f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(-42, 1023, 0) == Catch::Approx(-4.105571746826171875f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(-69, 0, 4095) == Catch::Approx(-1.68498170375823974609375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(-69, 4095, 0) == Catch::Approx(-1.68498170375823974609375f));
}

// Test for condition when sensorValue is above the maximum range value (sensorValue > rangeMax), which should return a percentage greater than 100% indicating that the sensor value is above the calibration range.
// Note 1: The expected values are calculated based on the formula used in the calculateMoisturePercentage function.
// Note 2: Not yet implemented is the logging of a warning when the sensor value is above the calibration range. This will be added in a future update.
TEST_CASE("calculateMoisturePercentage with sensor value above maximum range value (sensorValue > rangeMax)", "[calculateMoisturePercentage]") {
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(101, 0, 100) == Catch::Approx(101.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(101, 100, 0) == Catch::Approx(101.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(564, 275, 550) == Catch::Approx(105.090911865234375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(564, 550, 275) == Catch::Approx(105.090911865234375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(640, 271, 564) == Catch::Approx(125.938568115234375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(640, 564, 271) == Catch::Approx(125.938568115234375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(2258, 1100, 2200) == Catch::Approx(105.27272796630859375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(2258, 2200, 1100) == Catch::Approx(105.27272796630859375f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(2304, 1085, 2258) == Catch::Approx(103.92156982421875f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(2304, 2258, 1085) == Catch::Approx(103.92156982421875f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1024, 0, 1023) == Catch::Approx(100.09775543212890625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1024, 1023, 0) == Catch::Approx(100.09775543212890625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(4096, 0, 4095) == Catch::Approx(100.02442169189453125f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(4096, 4095, 0) == Catch::Approx(100.02442169189453125f));
}

// Test for boundary values where sensorValue is equal to dryValue or wetValue, which should return 0% or 100% respectively, indicating that the soil is at the calibration extremes.
TEST_CASE("calculateMoisturePercentage boundary values", "[calculateMoisturePercentage]") {
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(275, 275, 550) == Catch::Approx(0.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(275, 550, 275) == Catch::Approx(0.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1100, 1100, 2200) == Catch::Approx(0.0f));  // inverted to range
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1100, 2200, 1100) == Catch::Approx(0.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(550, 275, 550) == Catch::Approx(100.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(550, 550, 275) == Catch::Approx(100.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(2200, 1100, 2200) == Catch::Approx(100.0f));  // inverted to range
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(2200, 2200, 1100) == Catch::Approx(100.0f));
}

// Test for normal operating conditions where sensorValue is within the calibration range, which should return a percentage between 0% and 100%, indicating the relative moisture level of the soil.
TEST_CASE("calculateMoisturePercentage calculates values correctly", "[calculateMoisturePercentage]") {
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(50, 0, 100) == Catch::Approx(50.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(50, 100, 0) == Catch::Approx(50.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(420, 275, 550) == Catch::Approx(52.72727203369140625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(420, 550, 275) == Catch::Approx(52.72727203369140625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(512, 271, 564) == Catch::Approx(82.2525634765625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(512, 564, 271) == Catch::Approx(82.2525634765625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1859, 1100, 2200) == Catch::Approx(69.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1859, 2200, 1100) == Catch::Approx(69.0f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1578, 1085, 2258) == Catch::Approx(42.02898406982421875f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(1578, 2258, 1085) == Catch::Approx(42.02898406982421875f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(69, 0, 1023) == Catch::Approx(6.744867801666259765625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(69, 1023, 0) == Catch::Approx(6.744867801666259765625f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(4094, 0, 4095) == Catch::Approx(99.97557830810546875f));
    REQUIRE(AWS::Utilities::SoilMoisture::calculateMoisturePercentage(4094, 4095, 0) == Catch::Approx(99.97557830810546875f));
}
