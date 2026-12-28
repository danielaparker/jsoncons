// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <jsoncons_ext/toon/decode_toon.hpp>
#include <jsoncons_ext/toon/encode_toon.hpp>
#include <catch/catch.hpp>
#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <iostream>

using namespace jsoncons;

TEST_CASE("toon::detail::exponential_to_decimal_notation")
{
    SECTION("10.0e-1")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("10.0e-1", str);
        std::string expected = "1";
        CHECK(expected == str);
    }
    SECTION("100e-2")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("100e-2", str);
        std::string expected = "1";
        CHECK(expected == str);
    }
    SECTION("-1234e-2")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("-1234e-2", str);
        std::string expected = "-12.34";
        CHECK(expected == str);
    }
    SECTION("-1234e-8")
    {
        std::string str;        
        toon::detail::exponential_to_decimal_notation("-1234e-8", str);
        std::string expected = "-0.00001234";
        CHECK(expected == str);
    }
    SECTION("-12e-2")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("-12e-2", str);
        std::string expected = "-0.12";
        CHECK(expected == str);
    }
    SECTION("0.1e-2")
    {
        std::string str;        
        toon::detail::exponential_to_decimal_notation("0.1e-2", str);
        std::string expected = "0.001";
        CHECK(expected == str);
    }
    SECTION("-1234.5678e-2")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("-1234.5678e-2", str);
        std::string expected = "-12.345678";
        CHECK(expected == str);
    }
    SECTION("-1234.5678e-8")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("-1234.5678e-8", str);
        std::string expected = "-0.000012345678";
        CHECK(expected == str);
    }
    SECTION("-1234e2")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("-1234e2", str);
        std::string expected = "-123400";
        CHECK(expected == str);
    }
    SECTION("-1234.56e2")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("-1234.56e2", str);
        std::string expected = "-123456";
        CHECK(expected == str);
    }
    SECTION("-1234.5678e2")
    {
        std::string str;
        toon::detail::exponential_to_decimal_notation("-1234.5678e2", str);
        std::string expected = "-123456.78";
        CHECK(expected == str);
    }
    SECTION("1e-18446744073709551615")
    {
        std::string str;
        auto result = toon::detail::exponential_to_decimal_notation("1e-18446744073709551615", str);
        CHECK_FALSE(result);
    }
}

TEST_CASE("toon is_number")
{
    SECTION("test1")
    {
        CHECK_FALSE(toon::detail::is_number("-"));
        CHECK(toon::detail::is_number("-0"));
        CHECK(toon::detail::is_number("-1"));
        CHECK_FALSE(toon::detail::is_number("-0a"));
        CHECK(toon::detail::is_number("00"));  // octal like
        CHECK_FALSE(toon::detail::is_number("-00"));
        CHECK_FALSE(toon::detail::is_number("0-0"));
        CHECK(toon::detail::is_number("-0.0"));
        CHECK(toon::detail::is_number("-1.1"));
        CHECK_FALSE(toon::detail::is_number("-0.0a"));
        CHECK(toon::detail::is_number("0"));
        CHECK(toon::detail::is_number("1"));
        CHECK(toon::detail::is_number("123456789"));
        CHECK_FALSE(toon::detail::is_number("123456789."));
        CHECK(toon::detail::is_number("123456789.0"));
        CHECK_FALSE(toon::detail::is_number("foo"));
        CHECK_FALSE(toon::detail::is_number("-foo"));
    }
}

TEST_CASE("toon array")
{
    SECTION("empty array")
    {
        std::string expected = R"([0]:)";
        std::string buffer;
        jsoncons::ojson j{jsoncons::json_array_arg};
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("array of empty arrays")
    {
        std::string expected = R"([2]:
  - [0]:
  - [0]:)";
        std::string buffer;
        auto j = jsoncons::ojson::parse(R"([[],[]])");
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("array of arrays of primitives")
    {
        std::string str = R"([["Foo","Bar"],[1,2,3]])";
        auto j = jsoncons::ojson::parse(str);

        std::string expected = R"([2]:
  - [2]: Foo,Bar
  - [3]: 1,2,3)";
        std::string buffer;
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("array of objects of primitives")
    {
        std::string str = R"([{"foo":1,"bar":2},{"foo":3,"bar":4}])";
        auto j = jsoncons::ojson::parse(str);

        std::string expected = R"([2]{foo,bar}:
  1,2
  3,4)";
        std::string buffer;
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("mixed array as list items")
    {
        std::string str = R"([{"foo":1,"bar":2},{"foo":3,"bar":4,"baz":5}])";
        auto j = jsoncons::ojson::parse(str);

        std::string expected = R"([2]:
  - foo: 1
    bar: 2
  - foo: 3
    bar: 4
    baz: 5)";
        std::string buffer;
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("nested arrays")
    {
        std::string expected = R"([2]:
  - id: 1
  - [1]:
    - id:)";

        std::string buffer;
        auto j = jsoncons::ojson::parse(R"([{"id": 1},[{"id": {}}]])");
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("arrays of arrays of objects")
    {
        std::string expected = R"(polygons[2]:
  - [2]:
    - x: 1
      y: 2
    - x: 3
      y: 4
  - [1]:
    - x: 5
      y: 6)";

        std::string buffer;
        auto j = jsoncons::ojson::parse(R"({"polygons":[[{"x":1,"y":2},{"x":3,"y":4}],[{"x":5,"y":6}]]})");
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
        CHECK(j == toon::decode_toon<ojson>(buffer));
    }
    SECTION("arrays of arrays of arrays")
    {
        std::string expected = R"([3]:
  - [2]:
    - [2]: 1,2
    - [0]:
  - a
  - [2]:
    - b
    - [1]: 3)";

        std::string buffer;
        auto j = jsoncons::ojson::parse(R"([[[1,2],[]],"a",["b",[3]]])");
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
        CHECK(j == toon::decode_toon<ojson>(buffer));
    }
    SECTION("list items with an object as the first member")
    {
        std::string expected = R"([2]:
  - user:
      name: Ann
    id: 1
  - user:
    id: 2)";

        std::string buffer;
        auto j = jsoncons::ojson::parse(R"([{"user":{"name":"Ann"},"id":1},{"user":{},"id":2}])");
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
        CHECK(j == toon::decode_toon<ojson>(buffer));
    }
}

TEST_CASE("toon object")
{
    SECTION("object")
    {
        std::string str = R"({"foo":{}})";
        auto j = jsoncons::ojson::parse(str);

        std::string expected = R"(foo:)";
        std::string buffer;
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("empty key")
    {
        std::string str = R"({"" : 1})";
        auto j = jsoncons::ojson::parse(str);

        std::string expected = R"("": 1)";
        std::string buffer;
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
    SECTION("nested object")
    {
        std::string str = R"({
  "foo": {
    "bar": 1,
    "baz": 2
  },
  "quux": [1, 2, 3]
})";
        auto j = jsoncons::ojson::parse(str);

        std::string expected = R"(foo:
  bar: 1
  baz: 2
quux[3]: 1,2,3)";

        std::string buffer;
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);

    }
}

TEST_CASE("toon examples")
{
    SECTION("Example 1")
    {
        std::string str = R"({
  "context": {
    "task": "Our favorite hikes together",
    "location": "Boulder",
    "season": "spring_2025"
  },
  "friends": ["ana", "luis", "sam"],
  "hikes": [
    {
      "id": 1,
      "name": "Blue Lake Trail",
      "distanceKm": 7.5,
      "elevationGain": 320,
      "companion": "ana",
      "wasSunny": true
    },
    {
      "id": 2,
      "name": "Ridge Overlook",
      "distanceKm": 9.2,
      "elevationGain": 540,
      "companion": "luis",
      "wasSunny": false
    },
    {
      "id": 3,
      "name": "Wildflower Loop",
      "distanceKm": 5.1,
      "elevationGain": 180,
      "companion": "sam",
      "wasSunny": true
    }
  ]
}
        )";
        auto j = jsoncons::ojson::parse(str);

        std::string expected = R"(context:
  task: Our favorite hikes together
  location: Boulder
  season: spring_2025
friends[3]: ana,luis,sam
hikes[3]{id,name,distanceKm,elevationGain,companion,wasSunny}:
  1,Blue Lake Trail,7.5,320,ana,true
  2,Ridge Overlook,9.2,540,luis,false
  3,Wildflower Loop,5.1,180,sam,true)";

        std::string buffer;
        toon::encode_toon(j, buffer);
        CHECK(expected == buffer);
    }
}

