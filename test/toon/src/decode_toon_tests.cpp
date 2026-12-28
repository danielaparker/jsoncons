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

namespace toon = jsoncons::toon;

TEST_CASE("decode_toon tests")
{
    SECTION("test 1")
    {
        auto expected = jsoncons::ojson::parse(R"({
    "context": {
        "task": "Our favorite hikes together",
        "location": "Boulder",
        "season": "spring_2025"
    },
    "friends": [
        "ana",
        "luis",
        "sam"
    ],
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
})");

        std::string toon_str = R"(context:
  task: Our favorite hikes together
  location: Boulder
  season: spring_2025
friends[3]: ana,luis,sam
hikes[3]{id,name,distanceKm,elevationGain,companion,wasSunny}:
  1,Blue Lake Trail,7.5,320,ana,true
  2,Ridge Overlook,9.2,540,luis,false
  3,Wildflower Loop,5.1,180,sam,true)";

        auto result = toon::try_decode_toon<jsoncons::ojson>(toon_str);
        REQUIRE(result);
        CHECK(expected == *result);
        //std::cout << pretty_print(*result) << "\n";
    }
    SECTION("test 2")
    {
        auto expected = jsoncons::ojson::parse(R"({
    "orders": [
        {
            "orderId": "ORD-001",
            "customer": {
                "name": "Alice Chen",
                "email": "alice@example.com"
            },
            "items": [
                {
                    "sku": "WIDGET-A",
                    "quantity": 2,
                    "price": 29.99
                },
                {
                    "sku": "GADGET-B",
                    "quantity": 1,
                    "price": 49.99
                }
            ],
            "total": 109.97,
            "status": "shipped"
        },
        {
            "orderId": "ORD-002",
            "customer": {
                "name": "Bob Smith",
                "email": "bob@example.com"
            },
            "items": [
                {
                    "sku": "THING-C",
                    "quantity": 3,
                    "price": 15
                }
            ],
            "total": 45,
            "status": "delivered"
        }
    ]
})");

        std::string toon_str = R"(orders[2]:
  - orderId: ORD-001
    customer:
      name: Alice Chen
      email: alice@example.com
    items[2]{sku,quantity,price}:
      WIDGET-A,2,29.99
      GADGET-B,1,49.99
    total: 109.97
    status: shipped
  - orderId: ORD-002
    customer:
      name: Bob Smith
      email: bob@example.com
    items[1]{sku,quantity,price}:
      THING-C,3,15
    total: 45
    status: delivered)";

        std::stringstream is(toon_str);
        auto result = toon::try_decode_toon<jsoncons::ojson>(is);
        REQUIRE(result);
        CHECK(expected == *result);
    }
}

TEST_CASE("decode_toon number with a zero integer part")
{
    auto decode = [](const std::string& s) { return toon::decode_toon<jsoncons::ojson>(s); };

    SECTION("fraction")
    {
        CHECK(decode("0.5").as<double>() == 0.5);
        CHECK(decode("-0.5").as<double>() == -0.5);
        CHECK(decode("0.25").as<double>() == 0.25);
        CHECK(decode("0.08").as<double>() == 0.08);
        CHECK(decode("0.0").as<double>() == 0.0);
        CHECK(decode("[3]: 0.25,-0.001,1.5") == jsoncons::ojson::parse("[0.25,-0.001,1.5]"));
        CHECK(decode("a: 0.05") == jsoncons::ojson::parse(R"({"a":0.05})"));
    }
    SECTION("fraction and exponent")
    {
        CHECK(decode("0.5e3").as<double>() == 500);
        CHECK(decode("-0.12e2").as<double>() == -12);
        CHECK(decode("0.55e1").as<double>() == 5.5);
        CHECK(decode("0.5e-3").as<double>() == 0.0005);
    }
    SECTION("not a number")
    {
        CHECK(decode("0.5.3") == jsoncons::ojson("0.5.3"));
        CHECK(decode("0.5-3") == jsoncons::ojson("0.5-3"));
    }
    SECTION("round trip")
    {
        auto expected = jsoncons::ojson::parse(R"([0.5,-0.25,0.1,1e-05,{"a":0.05}])");
        std::string s;
        toon::encode_toon(expected, s);
        CHECK(decode(s) == expected);
    }
}

TEST_CASE("toon strings, keys and field names round trip")
{
    for (const char* json_string : {
        R"(["1.", "1e", "1.e5", "-1.", "1-2"])",
        R"([{"a\nb":1}])",
        R"([{"a\"b":1,"c d":2}])",
        R"([{"":1}])",
        R"([{"a\"b":[1],"y":1}])",
        R"([{"|x":[null],"y":1}])",
        R"({"a\"b":[1,2]})",
        R"({"a\"b":[{"c:d":1},{"c:d":2}]})",
        R"({"":{"\":":[]}})"})
    {
        auto expected = jsoncons::ojson::parse(json_string);
        std::string s;
        toon::encode_toon(expected, s);
        INFO(s);
        CHECK(toon::decode_toon<jsoncons::ojson>(s) == expected);
    }
}
