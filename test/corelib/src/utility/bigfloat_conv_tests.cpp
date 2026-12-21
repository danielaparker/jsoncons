// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h"
#endif

#include <jsoncons/utility/bigfloat_conv.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <jsoncons/utility/bigdec.hpp>

#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <limits>
#include <iostream>
#include <catch/catch.hpp>

namespace {

void expect_bigdec(
    const jsoncons::bigdec& actual,
    const char* expectedMantissa,
    int64_t expectedScale)
{
    CHECK(actual.unscaled().to_string() == expectedMantissa);
    CHECK(actual.scale() == expectedScale);

    if (actual.scale() != expectedScale)
    {
        std::cout << "actual: " << actual << ", expectedMantissa: " << expectedMantissa << ", actualScale: " << actual.scale() << ", expectedScale: " << expectedScale << "\n";
    }
}

void expect_bigdec(
    const jsoncons::bigdec& b,
    const char* expectedMantissa,
    int64_t expectedScale,
    const char* expectedStr)
{
    CHECK(b.unscaled().to_string() == expectedMantissa);
    CHECK(b.scale() == expectedScale);
    std::string str;
    append_to_string(b, str); 
    CHECK(str == expectedStr);

    if (b.scale() != expectedScale || str != expectedStr)
    {
        std::cout << "bigdec: " << b << ", expectedMantissa: " << expectedMantissa << ", actualScale: " << b.scale() << ", expectedScale: " << expectedScale << ", str: " << str << "\n";
    }
}

}

TEST_CASE("cbor_bigfloat_conv tests")
{
    SECTION("test 1")
    {
        std::int64_t exponent = 0;
        jsoncons::bigint mantissa(5);
        jsoncons::bigdec value;
        auto ec = jsoncons::from_bigfloat(mantissa, exponent, value, 34);
        REQUIRE(ec == jsoncons::bignum_errc{});

        CHECK("5" == to_string(value));
    }
    SECTION("trailing-zero cancellation, negative mantissas, zero, and both exponent directions")
    {
        jsoncons::bigdec value;
        jsoncons::bignum_errc ec{};

        ec = jsoncons::from_bigfloat(jsoncons::bigint(7), -3, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(value, "875", 3);

        ec = jsoncons::from_bigfloat(jsoncons::bigint(12), -3, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "15", 1
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(-12), -3, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "-15", 1
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(1), 0, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "1", 0
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(125), 3, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "1", -3, "1e3"
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(-7), 2, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "-28", 0, "-28"
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(8), -3, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "1", 0
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(16), -2, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "4", 0
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(0), INT64_MIN, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 0
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(0), INT64_MAX, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 0
        );
    }    
    SECTION("Rounding tests (HALF_EVEN)")
    {
        jsoncons::bigdec value;
        jsoncons::bignum_errc ec{};

        // 1.25 -> 1.2 (tie, even)
        ec = jsoncons::from_bigfloat(jsoncons::bigint(5), -2, value, 1);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "12", 1
        );

        // 1.75 -> 1.8 (tie, odd rounds up)
        ec = jsoncons::from_bigfloat(jsoncons::bigint(7), -2, value, 1);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "18", 1
        );

        // -1.25 -> -1.2
        ec = jsoncons::from_bigfloat(jsoncons::bigint(-5), -2, value, 1);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "-12", 1
        );

        // -1.75 -> -1.8
        ec = jsoncons::from_bigfloat(jsoncons::bigint(-7), -2, value, 1);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "-18", 1
        );

        // 0.5 -> 0 (tie, even)
        ec = jsoncons::from_bigfloat(jsoncons::bigint(1), -1, value, 0);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 0
        );

        // 1.5 -> 2 (tie, odd rounds up)
        ec = jsoncons::from_bigfloat(jsoncons::bigint(3), -1, value, 0);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "2", 0
        );

        // 2.5 -> 2 (tie, even)
        ec = jsoncons::from_bigfloat(jsoncons::bigint(5), -1, value, 0);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(value,
            "2", 0
        );

        // 3.5 -> 4 (tie, odd rounds up)
        ec = jsoncons::from_bigfloat(jsoncons::bigint(7), -1, value, 0);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "4", 0
        );

        // -0.5 -> 0
        ec = jsoncons::from_bigfloat(jsoncons::bigint(-1), -1, value, 0);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 0
        );

        // -1.5 -> -2
        ec = jsoncons::from_bigfloat(jsoncons::bigint(-3), -1, value, 0);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "-2", 0
        );
    }
    SECTION("Very small values and exponent boundaries")
    {
        jsoncons::bigdec value;
        jsoncons::bignum_errc ec{};

        constexpr int64_t MIN = INT64_MIN;
        constexpr int64_t MAX = INT64_MAX;

        // Must round to zero quickly, without computing 5^(2^63).
        ec = jsoncons::from_bigfloat(jsoncons::bigint(MIN), MIN, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 34
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(1), MIN, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 34
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(-1), MIN, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 34
        );

        // Zero must short-circuit even for extreme exponents.
        ec = jsoncons::from_bigfloat(jsoncons::bigint(0), MIN, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 0
        );

        ec = jsoncons::from_bigfloat(jsoncons::bigint(0), MAX, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 0
        );
        ec = jsoncons::from_bigfloat(jsoncons::bigint(1), MIN, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "0", 34
        );
    }
    SECTION("Limb-boundary tests")
    {
        jsoncons::bigdec value;
        jsoncons::bignum_errc ec{};

        // 2^64 * 2^-64 = 1
        ec = jsoncons::from_bigfloat(jsoncons::powb(jsoncons::bigint(2), 64), -64, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "1", 0
        );

        // 2^128 * 2^-128 = 1
        ec = jsoncons::from_bigfloat(jsoncons::powb(jsoncons::bigint(2), 128), -128, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "1", 0
        );

        // -(2^128) * 2^-127 = -2
        ec = jsoncons::from_bigfloat(-jsoncons::powb(jsoncons::bigint(2), 128), -127, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "-2", 0
        );

        // (2^64 + 1) * 2^-1
        // = 9223372036854775808.5
        ec = jsoncons::from_bigfloat(jsoncons::powb(jsoncons::bigint(2), 64) + jsoncons::bigint(1), -1, value, 34);
        REQUIRE_FALSE(ec != jsoncons::bignum_errc{});
        expect_bigdec(
            value,
            "92233720368547758085", 1
        );
    }
}
