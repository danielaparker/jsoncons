// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h" // test no inadvertant macro expansions
#endif

#include <jsoncons_ext/jsonpath/json_query.hpp>
#include <jsoncons/json.hpp>

#include <catch/catch.hpp>
#include <iostream>
#include <sstream>
#include <vector>
#include <map>
#include <utility>
#include <ctime>
#include <new>
#include <unordered_set> // std::unordered_set
#include <fstream>

using namespace jsoncons;

TEST_CASE("jsonpath json_query json test")
{
    jsoncons::json j;
    JSONCONS_TRY
    {
        j = jsoncons::json::parse(R"(
{ "store": {
    "book": [ 
      { "category": "reference",
        "author": "Nigel Rees",
        "title": "Sayings of the Century",
        "price": 8.95
      },
      { "category": "fiction",
        "author": "Evelyn Waugh",
        "title": "Sword of Honour",
        "price": 12.99
      },
      { "category": "fiction",
        "author": "Herman Melville",
        "title": "Moby Dick",
        "isbn": "0-553-21311-3",
        "price": 8.99
      }
    ]
  }
}
)");
    }
    JSONCONS_CATCH (const ser_error& e)
    {
        std::cout << e.what() << '\n';
    }

    SECTION("test 1")
    {
        auto result = jsonpath::json_query(j,"$..book[?(@.category == 'fiction')].title");
        auto expected = jsoncons::json::parse(R"(["Sword of Honour","Moby Dick"])");
        CHECK(expected == (result));
    }

    SECTION("test 2")
    {
        std::string expr = "$..book[?(@.category == 'fiction')].title";
        auto result = jsonpath::json_query(j,expr);
        auto expected = jsoncons::json::parse(R"(["Sword of Honour","Moby Dick"])");
        CHECK(expected == (result));
    }

    SECTION("test 3")
    {
        std::string expr = "$..book[?(@.title == 'Sword of Honour')].title";

        jsoncons::json expected("Sword of Honour");
        jsonpath::json_query(j, expr, 
            [expected](const jsoncons::string_view&, const jsoncons::json& title) {CHECK(expected == (title));});
    }
}

TEST_CASE("jsonpath normalized path test")
{
   const json j = jsoncons::json::parse(R"({"\\":0})");

   const std::string path = R"($['\\'])";
   auto paths = jsonpath::json_query(j, path, jsonpath::result_options::path);
   CHECK(1 == paths.size());

   auto result = jsonpath::json_query(j, paths[0].as_string_view());

   CHECK(1 == result.size());
   CHECK(0 == result[0].as<int>());
}

TEST_CASE("jsonpath json_query jsoncons::wjson test")
{
    jsoncons::wjson j;
    JSONCONS_TRY
    {
        j = jsoncons::wjson::parse(LR"(
{ "store": {
    "book": [ 
      { "category": "reference",
        "author": "Nigel Rees",
        "title": "Sayings of the Century",
        "price": 8.95
      },
      { "category": "fiction",
        "author": "Evelyn Waugh",
        "title": "Sword of Honour",
        "price": 12.99
      },
      { "category": "fiction",
        "author": "Herman Melville",
        "title": "Moby Dick",
        "isbn": "0-553-21311-3",
        "price": 8.99
      }
    ]
  }
}
)");
    }
    JSONCONS_CATCH (const ser_error& e)
    {
        std::cout << e.what() << '\n';
    }

    SECTION("test 1")
    {
        auto result = jsonpath::json_query(j,L"$..book[?(@.category == 'fiction')].title");
        auto expected = jsoncons::wjson::parse(LR"(["Sword of Honour","Moby Dick"])");
        CHECK(expected == (result));
    }
}


TEST_CASE("jsonpath arithmetic with integer operands that overflow")
{
    SECTION("division by a zero divisor")
    {
        json doc = json::parse(R"({"a":[{"n":1,"d":0}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n / @.d > 1e308)].n");
        CHECK(json::parse("[1]") == result);
    }

    SECTION("negative dividend over a zero divisor")
    {
        json doc = json::parse(R"({"a":[{"n":-1,"d":0}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n / @.d < -1e308)].n");
        CHECK(json::parse("[-1]") == result);
    }

    SECTION("uint64 division by a zero divisor")
    {
        json doc = json::parse(R"({"a":[{"n":18446744073709551615,"d":0}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n / @.d > 1e308)].n");
        CHECK(json::parse("[18446744073709551615]") == result);
    }

    SECTION("remainder with a zero divisor")
    {
        json doc = json::parse(R"({"a":[{"n":1,"d":0}]})");
        CHECK(json::array() == jsonpath::json_query(doc, "$.a[?(@.n % @.d == 1)].n"));
        CHECK(json::array() == jsonpath::json_query(doc, "$.a[?(@.n % @.d == 0)].n"));
    }

    SECTION("uint64 remainder with a zero divisor")
    {
        json doc = json::parse(R"({"a":[{"n":18446744073709551615,"d":0}]})");
        CHECK(json::array() == jsonpath::json_query(doc, "$.a[?(@.n % @.d == 0)].n"));
    }

    SECTION("quotient that is not representable")
    {
        json doc = json::parse(R"({"a":[{"n":-9223372036854775808,"d":-1}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n / @.d > 9e18)].n");
        CHECK(json::parse("[-9223372036854775808]") == result);
    }

    SECTION("remainder that is not representable")
    {
        json doc = json::parse(R"({"a":[{"n":-9223372036854775808,"d":-1}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n % @.d == 0)].n");
        CHECK(json::parse("[-9223372036854775808]") == result);
    }

    SECTION("sum that is not representable")
    {
        json doc = json::parse(R"({"a":[{"n":9223372036854775807,"d":9223372036854775807}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n + @.d > 9.3e18)].n");
        CHECK(json::parse("[9223372036854775807]") == result);
    }

    SECTION("difference that is not representable")
    {
        json doc = json::parse(R"({"a":[{"n":-9223372036854775808,"d":1}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n - @.d < -9.2e18)].n");
        CHECK(json::parse("[-9223372036854775808]") == result);
    }

    SECTION("product that is not representable")
    {
        json doc = json::parse(R"({"a":[{"n":9223372036854775807,"d":2}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(@.n * @.d > 9.3e18)].n");
        CHECK(json::parse("[9223372036854775807]") == result);
    }

    SECTION("negation that is not representable")
    {
        json doc = json::parse(R"({"a":[{"n":-9223372036854775808}]})");
        auto result = jsonpath::json_query(doc, "$.a[?(-@.n > 9e18)].n");
        CHECK(json::parse("[-9223372036854775808]") == result);
    }

    SECTION("index selector with INT64_MAX does not overflow")
    {
        json doc = json::parse("[1,2,3,4,5]");
        CHECK(json::array() == jsonpath::json_query(doc, "$[9223372036854775807]"));
    }

    SECTION("abs with INT64_MIN does not overflow")
    {
        json doc = json::parse(R"([{"n":-9223372036854775808},{"n":9223372036854775807}])");
        CHECK(json::parse("[-9223372036854775808,9223372036854775807]") == jsonpath::json_query(doc, "$[?abs(@.n) > 9e18].n"));
    }

    SECTION("results that fit stay integers")
    {
        json doc = json::parse(R"({"a":[{"n":7,"d":2}]})");
        CHECK(json::parse("[7]") == jsonpath::json_query(doc, "$.a[?(@.n + @.d == 9)].n"));
        CHECK(json::parse("[7]") == jsonpath::json_query(doc, "$.a[?(@.n - @.d == 5)].n"));
        CHECK(json::parse("[7]") == jsonpath::json_query(doc, "$.a[?(@.n * @.d == 14)].n"));
        CHECK(json::parse("[7]") == jsonpath::json_query(doc, "$.a[?(@.n / @.d == 3)].n"));
        CHECK(json::parse("[7]") == jsonpath::json_query(doc, "$.a[?(@.n % @.d == 1)].n"));
    }
}
