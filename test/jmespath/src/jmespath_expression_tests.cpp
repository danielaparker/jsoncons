// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h" // test no inadvertant macro expansions
#endif

#include <jsoncons_ext/jmespath/jmespath.hpp>
#include <jsoncons/json.hpp>

#include <iostream>
#include <catch/catch.hpp>

using jsoncons::json;
using jsoncons::ojson;
namespace jmespath = jsoncons::jmespath;

TEST_CASE("jmespath_expression tests")
{
    SECTION("Test 1")
    {
        std::string jtext = R"(
            {
              "people": [
                {
                  "age": 20,
                  "other": "foo",
                  "name": "Bob"
                },
                {
                  "age": 25,
                  "other": "bar",
                  "name": "Fred"
                },
                {
                  "age": 30,
                  "other": "baz",
                  "name": "George"
                }
              ]
            }
        )";

        auto expr = jmespath::make_expression<jsoncons::json>("sum(people[].age)");

        jsoncons::json doc = jsoncons::json::parse(jtext);

        jsoncons::json result = expr.evaluate(doc);
        CHECK(result == jsoncons::json(75.0));
    }    
    SECTION("Test 2")
    {
        std::string jtext = R"(
{
    "group": {
      "value": 1
    },
    "array": [
      {"value": 2}
    ]
}
        )";

        jsoncons::json doc = jsoncons::json::parse(jtext);

        auto expr1 = jmespath::make_expression<jsoncons::json>("group.value");
        jsoncons::json result1 = expr1.evaluate(doc);
        CHECK(jsoncons::json(1) == result1);

        auto expr2 = jmespath::make_expression<jsoncons::json>("array[0].value");
        jsoncons::json result2 = expr2.evaluate(doc);
        CHECK(jsoncons::json(2) == result2);

        auto expr3 = jmespath::make_expression<jsoncons::json>("nullable.value");
        jsoncons::json result3 = expr3.evaluate(doc);
        CHECK(result3 == jsoncons::json::null());
    }
}

TEST_CASE("jmespath issue") 
{
    SECTION("issue 1")
    {
        std::string jtext = R"(
        {
          "locations": [
            {"name": "Seattle", "state": "WA"},
            {"name": "New York", "state": "NY"},
            {"name": "Bellevue", "state": "WA"},
            {"name": "Olympia", "state": "WA"}
          ]
        }        
        )";

        std::string expr = R"(
        {
            name: locations[].name,
            state: locations[].state
        }
        )";

        auto doc = jsoncons::ojson::parse(jtext);

        auto result = jmespath::search(doc, expr);

        //std::cout << pretty_print(result) << "\n\n";
    }
    SECTION("parentheses issue")
    {
        auto doc = jsoncons::json::parse(R"(
    {"foo" : [[0, 1], [2, 3], [4, 5]]}
        )");

        auto expected = jsoncons::json::parse(R"([0, 1])");

        std::string query = R"((foo[*])[0])";
        auto expr = jmespath::make_expression<jsoncons::json>(query);

        jsoncons::json result = expr.evaluate(doc);
        //std::cout << pretty_print(result) << "\n";
        CHECK(expected == result);
    }
}

TEST_CASE("jmespath issue 605")
{
    SECTION("function with 1 arg")
    {
        std::string query = R"(
to_array("gw:GWallInfo"."gw:DocumentStatistics"."gw:ContentGroups"."gw:ContentGroup" || 
    "gw:DocumentStatistics"."gw:ContentGroups"."gw:ContentGroup")
)";

        auto expr = jsoncons::jmespath::make_expression<jsoncons::json>(query);
        jsoncons::json j;
        j["gw:DocumentStatistics"]["gw:ContentGroups"]["gw:ContentGroup"] = 9;
        auto result = expr.evaluate(j);
        REQUIRE(result.is_array());
        REQUIRE_FALSE(result.empty());
        CHECK(9 == result[0]);

        //std::cout << pretty_print(result) << "\n\n";
    }
    SECTION("function with 2 args")
    {
        std::string query = R"(starts_with(B || A,null || 'a'))";

        auto expr = jsoncons::jmespath::make_expression<jsoncons::json>(query);
        jsoncons::json j;
        j["A"] = "ab";
        //auto result = jsoncons::jmespath::search(j, expr);
        auto result = expr.evaluate(j);
        //std::cout << result << "\n";

        CHECK(result.as<bool>());
    }
    SECTION("function with 2 args (2)")
    {
        std::string query = R"(starts_with(A || B,null || 'a'))";

        auto expr = jsoncons::jmespath::make_expression<jsoncons::json>(query);
        jsoncons::json j;
        j["A"] = "ab";
        //auto result = jsoncons::jmespath::search(j, expr);
        auto result = expr.evaluate(j);
        //std::cout << result << "\n";

        CHECK(result.as<bool>());
    }
}

TEST_CASE("jmespath issue 620")
{
    SECTION("function with 1 arg")
    {
        std::string doc = R"(
{
    "parent": {
        "child": {
            "a" : { "kind": "a" },
            "b" : { "kind": "b" },
            "c" : { "kind": "b" },
            "d" : { "kind": "c" }
        }
    }
}
        )";

        auto expected = jsoncons::json::parse(R"(["b", "b"])");

        auto compiled = jmespath::make_expression<jsoncons::json>("parent.child.*.kind[?@=='b']");
        auto result = compiled.evaluate(doc);
        //std::cout << result << "\n";

        //CHECK(expected == result);
    }
}


template <typename Json>
void test_merge_overwrites_values()
{
    const Json values = Json::parse(R"([null,true,42,"short","a string longer than the short string storage",[],[1],{}, {"nested":[2]}])");
    for (const auto& first : values.array_range())
    {
        for (const auto& second : values.array_range())
        {
            Json input;
            input["first"]["key"] = first;
            input["first"]["retained"] = 1;
            input["second"]["key"] = second;
            input["second"]["added"] = 2;
            const Json original = input;
            Json expected;
            expected["key"] = second;
            expected["retained"] = 1;
            expected["added"] = 2;

            INFO("first: " << first << ", second: " << second);
            CHECK(jmespath::search(input, "merge(first, second)") == expected);
            CHECK(jmespath::search(input, "{a:first,b:second}.merge(a, b)") == expected);
            CHECK(input == original);
        }
    }

    const Json input = Json::parse(R"({"a":{"key":[1]},"b":{"key":{"x":2}},"c":{"key":[3]}})");
    CHECK(jmespath::search(input, "merge(a, b, c)") == input.at("c"));
    CHECK(jmespath::search(input, "merge(a)") == input.at("a"));
    CHECK(jmespath::search(input, "merge(a, `{}`)") == input.at("a"));
    CHECK(jmespath::search(input, "merge(`{}`, a)") == input.at("a"));
    CHECK_THROWS(jmespath::search(input, "merge(a, `[]`)"));
}

TEST_CASE("jmespath merge overwrites values")
{
    SECTION("json")
    {
        test_merge_overwrites_values<json>();
    }
    SECTION("ojson")
    {
        test_merge_overwrites_values<ojson>();
    }
}

TEST_CASE("jmespath literal after pipe")
{
    auto doc = json::parse(R"({"a":{"b":1},"c":[{"d":1}]})");

    CHECK(jmespath::search(doc, "a | `1`") == json(1));
    CHECK(jmespath::search(doc, "a | 'x'") == json("x"));
    CHECK(jmespath::search(doc, "a | b | `3`") == json(3));
    CHECK(jmespath::search(doc, "a | `[1,2]`[1]") == json(2));
    CHECK(jmespath::search(doc, "[a | `1`]") == json::parse("[1]"));
    CHECK(jmespath::search(doc, "c[*].[d | `1`]") == json::parse("[[1]]"));
}

TEST_CASE("jmespath unexpected character in function arguments or multi-select hash")
{
    std::vector<std::string> exprs = {"length(@@)", "length(a b)", "abs(a]", "{1:2}", "{*}", "{]", "{-1}"};

    for (const auto& expr : exprs)
    {
        std::error_code ec;
        jmespath::make_expression<json>(expr, ec);
        CHECK(ec); //-V521
    }

    auto doc = json::parse(R"({"a":[1,2],"b":3})");
    CHECK(jmespath::search(doc, "length(a)") == json(2));
    CHECK(jmespath::search(doc, "{ x: b, y: length(a) }") == json::parse(R"({"x":3,"y":2})"));
}

TEST_CASE("jmespath pipe binds more loosely than or, and, not and comparisons")
{
    auto doc = json::parse(R"({"a":{"c":5},"b":{"c":7},"x":1})");

    CHECK(jmespath::search(doc, "a || b | c") == json(5));
    CHECK(jmespath::search(doc, "x && b | c") == json(7));
    CHECK(jmespath::search(doc, "!x | c") == json::null());
    CHECK(jmespath::search(doc, "x == `1` | c") == json::null());
    CHECK(jmespath::search(doc, "(a || b) | c") == json(5));
}

TEST_CASE("jmespath pipe inside a function argument")
{
    auto doc = json::parse(R"({"a":10,"b":{"a":1},"c":[1,2,3],"d":{"b":{"a":5},"a":6}})");

    // The arguments after the pipe see the same current node as the first one
    CHECK(jmespath::search(doc, "not_null(b | missing, a)") == json(10));
    CHECK(jmespath::search(doc, "not_null(c | missing, b | missing, a)") == json(10));
    CHECK(jmespath::search(doc, "merge(b | {x: a}, {y: a})") == json::parse(R"({"x":1,"y":10})"));
    CHECK(jmespath::search(doc, "contains(c | [1:], b.a)") == json(false));

    // A pipe outside the function still sets the current node of every argument
    CHECK(jmespath::search(doc, "d | not_null(b | missing, a)") == json(6));
    CHECK(jmespath::search(doc, "not_null(b | not_null(a | missing, missing), a)") == json(10));
}

TEST_CASE("jmespath pipe inside parentheses")
{
    auto doc = json::parse(R"({"a":{"c":5},"b":{"c":7},"x":1})");

    CHECK(jmespath::search(doc, "(a | c) == `5`") == json(true));
    CHECK(jmespath::search(doc, "`5` == (a | c)") == json(true));
    CHECK(jmespath::search(doc, "(a | c) < (b | c)") == json(true));
    CHECK(jmespath::search(doc, "x && (b | c)") == json(7));
    CHECK(jmespath::search(doc, "(a | c) == `5` && x") == json(1));
    CHECK(jmespath::search(doc, "[(a | c), x]") == json::parse("[5,1]"));
    CHECK(jmespath::search(doc, "b | (c)") == json(7));
}

TEST_CASE("jmespath not applied to a projection")
{
    auto doc = json::parse(R"({"a":[{"b":1},{"b":2}],"e":[],"o":{"x":1},"n":null})");

    CHECK(jmespath::search(doc, "!a[*]") == json(false));
    CHECK(jmespath::search(doc, "!a[*].b") == json(false));
    CHECK(jmespath::search(doc, "!a[*].c") == json(true));
    CHECK(jmespath::search(doc, "!e[]") == json(true));
    CHECK(jmespath::search(doc, "!o.*") == json(false));
    CHECK(jmespath::search(doc, "!a[1:]") == json(false));
    CHECK(jmespath::search(doc, "!a[?b == `3`]") == json(true));
    CHECK(jmespath::search(doc, "!!a[*]") == json(true));
    CHECK(jmespath::search(doc, "!e[*] && o.x") == json(1));
    CHECK(jmespath::search(doc, "!e[*] == `true`") == json(true));
    CHECK(jmespath::search(doc, "a[?!c[*]].b") == json::parse("[1,2]"));
}

TEST_CASE("jmespath parenthesized projection as an operand")
{
    auto doc = json::parse(R"({"a":[{"b":1},{"b":2}],"e":[],"x":1})");

    CHECK(jmespath::search(doc, "!(a[*])") == json(false));
    CHECK(jmespath::search(doc, "(e[*]) || x") == json(1));
    CHECK(jmespath::search(doc, "x && (a[*].b)") == json::parse("[1,2]"));
    CHECK(jmespath::search(doc, "(a[*].b) == `[1,2]`") == json(true));
    CHECK(jmespath::search(doc, "`[1,2]` == (a[*].b)") == json(true));
    CHECK(jmespath::search(doc, "(a[*].b)[0]") == json(1));
    CHECK(jmespath::search(doc, "[(a[*].b), x]") == json::parse("[[1,2],1]"));
}

TEST_CASE("jmespath unbalanced right parenthesis")
{
    std::vector<std::string> exprs = {"a)", "a)b", "@)", "foo.bar)baz", "(a))", "a | b)"};

    for (const auto& expr : exprs)
    {
        std::error_code ec;
        jmespath::make_expression<json>(expr, ec);
        CHECK(ec == jmespath::jmespath_errc::unbalanced_parentheses); //-V521
    }
}

TEST_CASE("jmespath unpaired codepoint escape")
{
    std::vector<std::string> exprs = {"\"\\udc00\"", "\"a\\udfffb\"", "\"\\ud800\\u0041\"", "\"\\ud834\\ud834\""};

    for (const auto& expr : exprs)
    {
        std::error_code ec;
        jmespath::make_expression<json>(expr, ec);
        CHECK(ec == jmespath::jmespath_errc::invalid_codepoint); //-V521
    }

    std::error_code ec;
    jmespath::make_expression<json>("\"\\ud834\\udd1e\"", ec);
    CHECK_FALSE(ec);
}

TEST_CASE("jmespath integer boundary overflow")
{
    SECTION("abs with INT64_MIN does not overflow")
    {
        json doc = json::parse("-9223372036854775808");
        auto result = jmespath::search(doc, "abs(@)");
        CHECK(result.is_double());
        CHECK(result.as_double() == 9223372036854775808.0);
    }

    SECTION("index selector with INT64_MAX does not overflow")
    {
        json doc = json::parse("[1,2,3,4,5]");
        CHECK(json::null() == jmespath::search(doc, "[9223372036854775807]"));
    }
}

TEST_CASE("jmespath filter expression on a value that is not an array")
{
    json doc = json::parse(R"({"name": "x", "object": {"name": "x"}, "number": 5, "null": null})");

    std::vector<std::string> exprs = {
        "missing[?contains(name, 'x')]",
        "missing[?name == 'x']",
        "object[?name == 'x']",
        "object[?name == 'x'].name",
        "number[?abs(@) == `5`]",
        "\"null\"[?!name]",
        "[?name == 'x']"
    };

    for (const auto& expr : exprs)
    {
        CAPTURE(expr);
        CHECK(json::null() == jmespath::search(doc, expr));
    }
}
