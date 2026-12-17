// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <ctime>
#include <limits>
#include <map>
#include <sstream>
#include <utility>
#include <vector>

#include <catch/catch.hpp>

#include <jsoncons/json.hpp>
#include <jsoncons/json_encoder.hpp>

TEST_CASE("json integer as string")
{
    SECTION("0xabcdef")
    {
        jsoncons::json doc("0xabcdef");
        CHECK(doc.as<int32_t>() == 11259375);
    }
    SECTION("0x123456789")
    {
        jsoncons::json doc("0x123456789");
        CHECK(doc.as<int64_t>() == 4886718345);
    }
    SECTION("0XABCDEF")
    {
        jsoncons::json doc("0XABCDEF");
        CHECK(doc.as<uint32_t>() == 11259375u);
    }
    SECTION("0X123456789")
    {
        jsoncons::json doc("0X123456789");
        CHECK(doc.as<uint64_t>() == 4886718345);
    }
    SECTION("0x0")
    {
        jsoncons::json doc("0x0");
        CHECK(0 == doc.as<int>());
    }
    SECTION("0777")
    {
        jsoncons::json doc("0777");
        CHECK(doc.as<int>() == 511);
    }
    SECTION("0b1001")
    {
        jsoncons::json doc("0b1001");
        CHECK(9 == doc.as<int>());
    }
    SECTION("0B1001")
    {
        jsoncons::json doc("0B1001");
        CHECK(9 == doc.as<int>());
    }
}

TEST_CASE("json::is_object on proxy")
{
    jsoncons::json root = jsoncons::json::parse(R"({"key":"value"})");

    CHECK_FALSE(root.contains("key1"));
    CHECK(root["key1"].is_object());
    CHECK(root.contains("key1"));
}

TEST_CASE("json::as<jsoncons::string_view>()")
{
    std::string s1("Short");
    jsoncons::json j1(s1);
    CHECK(j1.as<jsoncons::string_view>() == jsoncons::string_view(s1));

    std::string s2("String to long for short string");
    jsoncons::json j2(s2);
    CHECK(j2.as<jsoncons::string_view>() == jsoncons::string_view(s2));
}

TEST_CASE("json::as<jsoncons::bigint>()")
{
    SECTION("from integer")
    {
        jsoncons::json doc(-1000);
        CHECK(bool(doc.as<jsoncons::bigint>() == jsoncons::bigint(-1000)));
    }
    SECTION("from unsigned integer")
    {
        jsoncons::json doc(1000u);
        CHECK(bool(doc.as<jsoncons::bigint>() == jsoncons::bigint(1000u)));
    }
    SECTION("from double")
    {
        jsoncons::json doc(1000.0);
        CHECK(bool(doc.as<jsoncons::bigint>() == jsoncons::bigint(1000)));
    }
    SECTION("from bigint")
    {
        std::string s = "-18446744073709551617";
        jsoncons::json doc(s,  jsoncons::semantic_tag::bigint);
        CHECK(bool(doc.as<jsoncons::bigint>() == jsoncons::bigint(s)));
    }
}

#if (defined(__GNUC__) || defined(__clang__)) && defined(JSONCONS_HAS_NATIVE_INT128) 
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
TEST_CASE("json::as<__int128>()")
{
    std::string s1 = "-18446744073709551617";

    __int128 n{};
    auto result = jsoncons::dec_to_integer(s1.data(),s1.size(), n);
    REQUIRE(result.ec == std::errc{});

    jsoncons::json doc(s1);

    __int128 val = doc.as<__int128>();

    std::string s2;
    jsoncons::append_to_string(val, s2);

    std::string s3;
    jsoncons::append_to_string(n, s3);

    CHECK((n == val));
}

TEST_CASE("json::as<unsigned __int128>()")
{
    std::string s1 = "18446744073709551616";

    unsigned __int128 n{};

    auto result = jsoncons::dec_to_integer(s1.data(),s1.size(), n);
    REQUIRE(result.ec == std::errc{});

    jsoncons::json doc(s1);

    unsigned __int128 val = doc.as<unsigned __int128>();

    std::string s2;
    jsoncons::append_to_string(val, s2);
    std::string s3;
    jsoncons::append_to_string(n, s3);

    CHECK((n == val));
}
#pragma GCC diagnostic pop
#endif

TEST_CASE("as integer from double tests")
{
    SECTION("in range")
    {
        CHECK(jsoncons::json::parse("1.5").as<int64_t>() == 1);
        CHECK(jsoncons::json::parse("-1.5").as<int64_t>() == -1);
        CHECK(jsoncons::json::parse("255.9").as<uint8_t>() == 255);
        CHECK(jsoncons::json::parse("-9223372036854775808.0").as<int64_t>() ==
            (std::numeric_limits<int64_t>::lowest)());
    }
    SECTION("out of range")
    {
        CHECK_FALSE(jsoncons::json::parse("1e30").try_as<int64_t>());
        CHECK_FALSE(jsoncons::json::parse("1e30").try_as<int32_t>());
        CHECK_FALSE(jsoncons::json::parse("-1.5").try_as<uint64_t>());
        CHECK_FALSE(jsoncons::json::parse("300.0").try_as<uint8_t>());
        CHECK_FALSE(jsoncons::json::parse("9223372036854775808.0").try_as<int64_t>());
        CHECK_FALSE(jsoncons::json::parse("18446744073709551616.0").try_as<uint64_t>());
    }
    SECTION("not a number")
    {
        jsoncons::json doc(std::numeric_limits<double>::quiet_NaN());
        REQUIRE(doc.is_double());
        CHECK_FALSE(doc.try_as<int64_t>());
        CHECK_FALSE(doc.try_as<uint64_t>());
    }
}

TEST_CASE("as byte string tests")
{
    SECTION("byte_string_arg hint")
    {
        std::vector<uint8_t> v = {'H','e','l','l','o'};
        jsoncons::json doc(jsoncons::byte_string_arg, v, jsoncons::semantic_tag::base64);
        jsoncons::json sj(doc.as<std::string>());

        auto u = sj.as<std::vector<uint8_t>>(jsoncons::byte_string_arg,
                                             jsoncons::semantic_tag::base64);

        CHECK(u == v);
    }
    SECTION("as std::vector<char>")
    {
        std::vector<char> v = {'H','e','l','l','o'};
        jsoncons::json doc(jsoncons::byte_string_arg, v, jsoncons::semantic_tag::base64);

        auto u = doc.as<std::vector<char>>();

        CHECK(u == v);
    }
    SECTION("as<std::vector<char>>(jsoncons::byte_string_arg, ...")
    {
        std::vector<char> v = {'H','e','l','l','o'};
        jsoncons::json doc(jsoncons::byte_string_arg, v, jsoncons::semantic_tag::base64);
        jsoncons::json sj(doc.as<std::string>());

        auto u = sj.as<std::vector<char>>(jsoncons::byte_string_arg,
                                          jsoncons::semantic_tag::base64);

        CHECK(u == v);
    }
}

TEST_CASE("json::as<std::vector<jsoncons::json>>()")
{
    SECTION("array of objects")
    {
        jsoncons::json doc = jsoncons::json::parse(R"([{"a":1},{"b":2}])");

        std::vector<jsoncons::json> v = doc.as<std::vector<jsoncons::json>>();

        REQUIRE(v.size() == 2);
        CHECK(v[0]["a"] == 1);
        CHECK(v[1]["b"] == 2);
    }
    SECTION("empty array")
    {
        jsoncons::json doc = jsoncons::json::parse(R"([])");

        std::vector<jsoncons::json> v = doc.as<std::vector<jsoncons::json>>();

        CHECK(v.empty());
    }
    SECTION("array of arrays")
    {
        jsoncons::json doc = jsoncons::json::parse(R"([[1,2],[]])");

        std::vector<jsoncons::json> v = doc.as<std::vector<jsoncons::json>>();

        REQUIRE(v.size() == 2);
        CHECK(v[0].size() == 2);
        CHECK(v[1].size() == 0);
    }
}

