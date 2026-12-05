#include <catch_amalgamated.hpp>
#include "irrigation_controller.h"

// Unit tests for math functions
// To run these test, run
// pio run -t test
// pio test -e test -f test_mapFloat -v

TEST_CASE("mapFloat maps values correctly", "[mapFloat]") {
    REQUIRE(mapFloat(0, 0, 100, 0, 1) == Catch::Approx(0.0));
    REQUIRE(mapFloat(50, 0, 100, 0, 1) == Catch::Approx(0.5));
    REQUIRE(mapFloat(100, 0, 100, 0, 1) == Catch::Approx(1.0));
}

TEST_CASE("mapFloat handles inverted ranges", "[mapFloat]") {
    REQUIRE(mapFloat(0, 100, 0, 0, 1) == Catch::Approx(1.0));
}

TEST_CASE("mapFloat boundary values", "[mapFloat]") {
    REQUIRE(mapFloat(0, 0, 100, 0, 1) == Catch::Approx(0.0));
    REQUIRE(mapFloat(100, 0, 100, 0, 1) == Catch::Approx(1.0));
    REQUIRE(mapFloat(0, 0, 100, 1, 0) == Catch::Approx(1.0));  // inverted to range
    REQUIRE(mapFloat(100, 0, 100, 1, 0) == Catch::Approx(0.0));
}

TEST_CASE("mapFloat with negative ranges", "[mapFloat]") {
    REQUIRE(mapFloat(-50, -100, 0, 0, 100) == Catch::Approx(50.0));
    REQUIRE(mapFloat(0, -100, 0, 0, 100) == Catch::Approx(100.0));
    REQUIRE(mapFloat(-100, -100, 0, 0, 100) == Catch::Approx(0.0));
}

TEST_CASE("mapFloat extrapolation", "[mapFloat]") {
    REQUIRE(mapFloat(-10, 0, 100, 0, 1) == Catch::Approx(-0.1));
    REQUIRE(mapFloat(150, 0, 100, 0, 1) == Catch::Approx(1.5));
}

TEST_CASE("mapFloat when in_min equals in_max", "[mapFloat]") {
    #ifdef ARDUINO
        REQUIRE(std::isnan(mapFloat(50, 100, 100, 0, 1)));
        REQUIRE(std::isnan(mapFloat(100, 100, 100, 0, 1)));
        REQUIRE(std::isnan(mapFloat(200, 100, 100, 0, 1)));
    #else
        REQUIRE_THROWS_AS(mapFloat(50, 100, 100, 0, 1), std::invalid_argument);
        REQUIRE_THROWS_AS(mapFloat(100, 100, 100, 0, 1), std::invalid_argument);
        REQUIRE_THROWS_AS(mapFloat(200, 100, 100, 0, 1), std::invalid_argument);
    #endif
}

TEST_CASE("mapFloat with zero output range", "[mapFloat]") {
    REQUIRE(mapFloat(50, 0, 100, 5, 5) == Catch::Approx(5.0));
    REQUIRE(mapFloat(0, 0, 100, 5, 5) == Catch::Approx(5.0));
    REQUIRE(mapFloat(100, 0, 100, 5, 5) == Catch::Approx(5.0));
}

TEST_CASE("mapFloat floating point precision", "[mapFloat]") {
    REQUIRE(mapFloat(1.234567f, 0.0f, 10.0f, 0.0f, 1.0f) == Catch::Approx(0.1234567f));
    REQUIRE(mapFloat(0.000001f, 0.0f, 1.0f, 0.0f, 100.0f) == Catch::Approx(0.0001f));
}

TEST_CASE("mapFloat large numbers", "[mapFloat]") {
    REQUIRE(mapFloat(5e5f, 0.0f, 1e6f, 0.0f, 100.0f) == Catch::Approx(50.0f));
    REQUIRE(mapFloat(1e6f, 0.0f, 1e6f, 0.0f, 100.0f) == Catch::Approx(100.0f));
}

TEST_CASE("mapFloat inverted both ranges", "[mapFloat]") {
    REQUIRE(mapFloat(100, 100, 0, 1, 0) == Catch::Approx(1.0));
    REQUIRE(mapFloat(50, 100, 0, 1, 0) == Catch::Approx(0.5));
    REQUIRE(mapFloat(0, 100, 0, 1, 0) == Catch::Approx(0.0));
}
