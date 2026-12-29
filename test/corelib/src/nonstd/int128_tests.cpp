// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/nonstd/int128.hpp>
#include <catch/catch.hpp>

using int128 = jsoncons::nonstd::int128;

TEST_CASE("nonstd int128 tests")
{
    SECTION("operator==")
    {
        CHECK(int128(0) == 0);
        CHECK(int128(1) == 1);
        CHECK(int128(-1) == -1);
        CHECK(int128(-2) == -2);
        CHECK(int128(INT64_MIN) == INT64_MIN);
        CHECK(int128(INT64_MAX) == INT64_MAX);
        CHECK(int128(UINT64_MAX) == UINT64_MAX);

        CHECK_FALSE(int128(UINT64_MAX) == -1);
        CHECK_FALSE(int128(-1) == UINT64_MAX);

        CHECK(-1 == int128(-1));
        CHECK_FALSE(-1 == int128(UINT64_MAX));
    }
    SECTION("int128 signed comparisons")
    {
        int128 a(-2);
        int128 b(-1);
        int128 c(0);
        int128 d(1);

        CHECK(a < b);
        CHECK(b < c);
        CHECK(c < d);

        CHECK(d > c);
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


