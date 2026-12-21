// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons_ext/bson/bson.hpp>
#include <jsoncons/json.hpp>

#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <limits>
#include <catch/catch.hpp>

using namespace jsoncons;

void check_decode_bson(const std::vector<uint8_t>& v, const jsoncons::json& expected)
{
    auto result = bson::decode_bson<jsoncons::json>(v);
    REQUIRE(result == expected);

    std::string s;
    for (auto c : v)
    {
        s.push_back(c);
    }
    std::istringstream is(s);
    jsoncons::json j2 = bson::decode_bson<jsoncons::json>(is);
    REQUIRE(j2 == expected);
}

TEST_CASE("bson hello world")
{
    check_decode_bson({0x16,0x00,0x00,0x00, // total document size
                       0x02, // string
                       'h','e','l','l','o', 0x00, // field name 
                       0x06,0x00,0x00,0x00, // size of value
                       'w','o','r','l','d',0x00, // field value and null terminator
                       0x00 // end of document
                      },jsoncons::json::parse("{\"hello\":\"world\"}"));
}

TEST_CASE("bson decimal128 that fills the conversion buffer")
{
    // -1.000000000000000000000000000000000E+6144
    std::vector<uint8_t> input = {0x18,0x00,0x00,0x00, // total document size
                                  0x13, // decimal128
                                  'a', 0x00, // field name
                                  0x00,0x00,0x00,0x00,0x0A,0x5B,0xC1,0x38, // low eight bytes, little endian
                                  0x93,0x8D,0x44,0xC6,0x4D,0x31,0xFE,0xDF, // high eight bytes, little endian
                                  0x00 // end of document
                                 };

    json j = bson::decode_bson<json>(input);
    CHECK(j.at("a").tag() == semantic_tag::float128);
    CHECK(j.at("a").as<std::string>() == "-1.000000000000000000000000000000000E+6144");

    std::vector<uint8_t> output;
    bson::encode_bson(j, output);
    CHECK(output == input);
}
