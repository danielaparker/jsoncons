// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/nonstd/uint128.hpp>
#include <catch/catch.hpp>

#include <cstdint>

namespace nonstd = jsoncons::nonstd;

using uint128 = jsoncons::nonstd::uint128;

namespace {

    bool product_is(uint64_t a_hi, uint64_t a_lo, uint64_t b_hi, uint64_t b_lo,
        uint64_t expected_hi, uint64_t expected_lo)
    {
        const nonstd::uint128 p = nonstd::uint128(a_hi, a_lo) * nonstd::uint128(b_hi, b_lo);
        return p.hi_ == expected_hi && p.lo_ == expected_lo;
    }

} // namespace

TEST_CASE("nonstd uint128 multiplication tests")
{
    SECTION("carry out of the middle terms")
    {
        // (2^64-1)^2 == 2^128 - 2^65 + 1
        CHECK(product_is(0, 0xFFFFFFFFFFFFFFFFULL, 0, 0xFFFFFFFFFFFFFFFFULL,
                         0xFFFFFFFFFFFFFFFEULL, 0x0000000000000001ULL));
        // 10^19 * 10^19
        CHECK(product_is(0, 0x8AC7230489E80000ULL, 0, 0x8AC7230489E80000ULL,
                         0x4B3B4CA85A86C47AULL, 0x098A224000000000ULL));
        CHECK(product_is(0x0123456789ABCDEFULL, 0xFEDCBA9876543210ULL,
                         0x1122334455667788ULL, 0x99AABBCCDDEEFF00ULL,
                         0x51C49B9264CE8B6BULL, 0x900C241C38BDF000ULL));
        CHECK(product_is(0x1122334455667788ULL, 0x99AABBCCDDEEFF00ULL,
                         0x0123456789ABCDEFULL, 0xFEDCBA9876543210ULL,
                         0x51C49B9264CE8B6BULL, 0x900C241C38BDF000ULL));
    }
    SECTION("one is the identity")
    {
        // 2^96 * 1
        CHECK(product_is(0x0000000100000000ULL, 0, 0, 1,
                         0x0000000100000000ULL, 0));
        CHECK(product_is(0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL, 0, 1,
                         0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL));
    }
    SECTION("terms weighted by 2^128 drop out of range")
    {
        // 2^64 * 2^64
        CHECK(product_is(1, 0, 1, 0, 0, 0));
        CHECK(product_is(0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL,
                         0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL, 0, 1));
    }
    SECTION("products that fit in 64 bits")
    {
        CHECK(product_is(0, 3, 0, 5, 0, 15));
        CHECK(product_is(0, 0, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL, 0, 0));
        // 2^32 * 2^32
        CHECK(product_is(0, 0x0000000100000000ULL, 0, 0x0000000100000000ULL, 1, 0));
    }
    SECTION("operator*=")
    {
        nonstd::uint128 x{0, 0xFFFFFFFFFFFFFFFFULL};
        x *= nonstd::uint128(0, 0xFFFFFFFFFFFFFFFFULL);
        CHECK(0xFFFFFFFFFFFFFFFEULL == x.hi_);
        CHECK(0x0000000000000001ULL == x.lo_);
    }
}

TEST_CASE("nonstd uint128 tests")
{
    SECTION("operator==")
    {
        CHECK(uint128(0) == 0);
        CHECK(uint128(1) == 1);
        CHECK_FALSE(uint128(0) == -1);
        CHECK_FALSE(uint128(UINT64_MAX) == -1);
        CHECK(uint128(UINT64_MAX) == UINT64_MAX);
        CHECK_FALSE(-1 == uint128(UINT64_MAX));
    }
    SECTION("uint128 basic comparisons")
    {
        uint128 a(0);
        uint128 b(1);
        uint128 c(2);

        CHECK(a < b);
        CHECK(b < c);
        CHECK(c > b);
        CHECK(b > a);

        CHECK(a <= b);
        CHECK(b <= b);
        CHECK(b <= c);

        CHECK(c >= b);
        CHECK(b >= b);
        CHECK(b >= a);

        CHECK_FALSE(b < b);
        CHECK_FALSE(b > b);
        CHECK_FALSE(b < a);
        CHECK_FALSE(b > c);
        CHECK_FALSE(b <= a);
        CHECK_FALSE(b >= c);
    }
}


