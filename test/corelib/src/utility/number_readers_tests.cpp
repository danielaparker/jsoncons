// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/utility/number_readers.hpp>
#include <clocale>
#include <iostream>
#include <catch/catch.hpp>

using namespace jsoncons;

TEST_CASE("jsoncons::to_integer tests")
{
    SECTION("")
    {
        std::string s = "-";
        int64_t val;
        auto result = jsoncons::to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);
    }
    SECTION("-")
    {
        std::string s = "-";
        int64_t val;
        auto result = jsoncons::to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);
    }
    SECTION("min int64_t")
    {
        std::string s = "-9223372036854775808";
        int64_t val;
        auto result = jsoncons::to_integer(s.data(), s.length(), val);
        REQUIRE(result);
        CHECK(val == (std::numeric_limits<int64_t>::min)());
    }
    SECTION("max int64_t")
    {
        std::string s = "9223372036854775807";
        int64_t val;
        auto result = jsoncons::to_integer(s.data(), s.length(), val);
        REQUIRE(result);
        CHECK(val == (std::numeric_limits<int64_t>::max)());
    }
    SECTION("max uint64_t")
    {
        std::string s = "18446744073709551615";
        uint64_t val;
        auto result = jsoncons::to_integer(s.data(), s.length(), val);
        REQUIRE(result);
        CHECK(val == (std::numeric_limits<uint64_t>::max)());
    }
    SECTION("min int64_t - 1")
    {
        std::string s = "-9223372036854775809";
        int64_t val;
        auto result = jsoncons::to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::result_out_of_range);
    }
    SECTION("max int64_t + 1")
    {
        std::string s = "9223372036854775808";
        int64_t val;
        auto result = jsoncons::to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::result_out_of_range);
    }
}

TEST_CASE("utility::dec_to_integer tests")
{
    SECTION("")
    {
        std::string s = "-";
        int64_t val;
        auto result = jsoncons::dec_to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);
    }
    SECTION("-")
    {
        std::string s = "-";
        int64_t val;
        auto result = jsoncons::dec_to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);
    }
    SECTION("max uint64_t")
    {
        std::string s = std::to_string((std::numeric_limits<uint64_t>::max)());
        uint64_t value{ 0 };
        auto result = jsoncons::dec_to_integer(s.data(), s.length(), value);
        REQUIRE(result);
        CHECK(value == (std::numeric_limits<uint64_t>::max)());
        s.push_back('0');
        auto result2 = jsoncons::dec_to_integer(s.data(), s.length(), value);
        REQUIRE_FALSE(result2);
    }
    SECTION("min int64_t")
    {
        std::string s = "-9223372036854775808";
        int64_t val;
        auto result = jsoncons::dec_to_integer(s.data(), s.length(), val);
        REQUIRE(result);
        CHECK(val == (std::numeric_limits<int64_t>::min)());
    }
    SECTION("max int64_t")
    {
        std::string s = "9223372036854775807";
        int64_t val;
        auto result = jsoncons::dec_to_integer(s.data(), s.length(), val);
        REQUIRE(result);
        CHECK(val == (std::numeric_limits<int64_t>::max)());
    }
    SECTION("min int64_t - 1")
    {
        std::string s = "-9223372036854775809";
        int64_t val;
        auto result = jsoncons::dec_to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::result_out_of_range);
    }
    SECTION("max int64_t + 1")
    {
        std::string s = "9223372036854775808";
        int64_t val;
        auto result = jsoncons::dec_to_integer(s.data(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::result_out_of_range);
    }
}

TEST_CASE("jsoncons::decstr_to_double tests")
{
    SECTION("minus overflow")
    {
        std::string s = "-50011731000E95978";
        double val;
        auto result = jsoncons::decstr_to_double(s.data(), s.length(), val);
        REQUIRE(result.ec == std::errc::result_out_of_range);
        auto result2 = jsoncons::decstr_to_double(s.c_str(), s.length(), val);
        REQUIRE(result2.ec == std::errc::result_out_of_range);
    }
    SECTION("overflow")
    {
        std::wstring s = L"50011731000E95978";
        double val;
        auto result = jsoncons::decstr_to_double(s.data(), s.length(), val);
        REQUIRE(result.ec == std::errc::result_out_of_range);
        auto result2 = jsoncons::decstr_to_double(s.c_str(), s.length(), val);
        REQUIRE(result2.ec == std::errc::result_out_of_range);
    }
    SECTION("stays inside s + length")
    {
        std::string s = "1.59";
        double val{0};
        auto result = jsoncons::decstr_to_double(s.data(), 3, val);
        REQUIRE(result);
        CHECK(1.5 == val);
        CHECK(s.data()+3 == result.ptr);

        std::wstring ws = L"1.59";
        double wval{0};
        auto wresult = jsoncons::decstr_to_double(ws.data(), 3, wval);
        REQUIRE(wresult);
        CHECK(1.5 == wval);
        CHECK(ws.data()+3 == wresult.ptr);
    }
    SECTION("empty")
    {
        std::string s = "1.5";
        double val{0};
        auto result = jsoncons::decstr_to_double(s.data(), 0, val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);

        std::wstring ws = L"1.5";
        double wval{0};
        auto wresult = jsoncons::decstr_to_double(ws.data(), 0, wval);
        REQUIRE_FALSE(wresult);
        CHECK(wresult.ec == std::errc::invalid_argument);
    }
    SECTION("locale")
    {
        std::string prev_loc = std::setlocale(LC_ALL, nullptr);
        if (std::setlocale(LC_NUMERIC, "de_DE.UTF-8"))
        {
            std::string s = "1234.5678";
            std::wstring ws = L"1234.5678";
            
            double val1{0};
            auto result1 = jsoncons::decstr_to_double(&s[0], s.length(), val1);
            CHECK(result1);
            CHECK(1234.5678 == val1);

            double val2{ 0 };
            auto result2 = jsoncons::decstr_to_double(&ws[0], ws.length(), val2);
            CHECK(result2);
            CHECK(1234.5678 == val2);
            
            double val3{0};
            auto result3 = jsoncons::decstr_to_double(s.c_str(), s.length(), val3);
            CHECK(result3);
            CHECK(1234.5678 == val3);

            double val4{ 0 };
            auto result4 = jsoncons::decstr_to_double(ws.c_str(), ws.length(), val4);
            CHECK(result4);
            CHECK(1234.5678 == val4);

            std::string s2 = "12.5";
            std::wstring ws2 = L"12.5";

            double val5{0};
            auto result5 = jsoncons::decstr_to_double(s2.c_str(), s2.length(), val5);
            CHECK(result5);
            CHECK(12.5 == val5);

            double val6{0};
            auto result6 = jsoncons::decstr_to_double(ws2.c_str(), ws2.length(), val6);
            CHECK(result6);
            CHECK(12.5 == val6);
        }
        std::setlocale(LC_ALL, prev_loc.c_str());
    }
}

TEST_CASE("jsoncons::decstr_to_double_unsafe tests")
{
    SECTION("consumes the whole string")
    {
        std::string s = "1.5";
        double val{0};
        auto result = jsoncons::decstr_to_double_unsafe(s.c_str(), s.length(), val);
        REQUIRE(result);
        CHECK(1.5 == val);
        CHECK(s.c_str()+s.length() == result.ptr);

        std::wstring ws = L"1.5";
        double wval{0};
        auto wresult = jsoncons::decstr_to_double_unsafe(ws.c_str(), ws.length(), wval);
        REQUIRE(wresult);
        CHECK(1.5 == wval);
        CHECK(ws.c_str()+ws.length() == wresult.ptr);
    }
    SECTION("stops short of the end")
    {
        std::string s = "1.5x";
        double val{0};
        auto result = jsoncons::decstr_to_double_unsafe(s.c_str(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);

        std::wstring ws = L"1.5x";
        double wval{0};
        auto wresult = jsoncons::decstr_to_double_unsafe(ws.c_str(), ws.length(), wval);
        REQUIRE_FALSE(wresult);
        CHECK(wresult.ec == std::errc::invalid_argument);
    }
    SECTION("empty")
    {
        std::string s;
        double val{0};
        auto result = jsoncons::decstr_to_double_unsafe(s.c_str(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);

        std::wstring ws;
        double wval{0};
        auto wresult = jsoncons::decstr_to_double_unsafe(ws.c_str(), ws.length(), wval);
        REQUIRE_FALSE(wresult);
        CHECK(wresult.ec == std::errc::invalid_argument);
    }
    SECTION("locale")
    {
        std::string prev_loc = std::setlocale(LC_ALL, nullptr);
        if (std::setlocale(LC_NUMERIC, "de_DE.UTF-8"))
        {
            std::string s = "12.5";
            double val{0};
            auto result = jsoncons::decstr_to_double_unsafe(s.c_str(), s.length(), val);
            CHECK(result);
            CHECK(12.5 == val);

            std::wstring ws = L"12.5";
            double wval{0};
            auto wresult = jsoncons::decstr_to_double_unsafe(ws.c_str(), ws.length(), wval);
            CHECK(wresult);
            CHECK(12.5 == wval);
        }
        std::setlocale(LC_ALL, prev_loc.c_str());
    }
}

TEST_CASE("jsoncons::hexstr_to_double_unsafe tests")
{
    SECTION("consumes the whole string")
    {
        std::string s = "0x1.8p1";
        double val{0};
        auto result = jsoncons::hexstr_to_double_unsafe(s.c_str(), s.length(), val);
        REQUIRE(result);
        CHECK(3.0 == val); // 0x1.8p1
        CHECK(s.c_str()+s.length() == result.ptr);
    }
    SECTION("stops short of the end")
    {
        std::string s = "0x1.8p1x";
        double val{0};
        auto result = jsoncons::hexstr_to_double_unsafe(s.c_str(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);
    }
    SECTION("empty")
    {
        std::string s;
        double val{0};
        auto result = jsoncons::hexstr_to_double_unsafe(s.c_str(), s.length(), val);
        REQUIRE_FALSE(result);
        CHECK(result.ec == std::errc::invalid_argument);
    }
}
