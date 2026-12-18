// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <jsoncons/json_encoder.hpp>
#include <jsoncons/json_parser.hpp>
#include <jsoncons/json_decoder.hpp>
#include <jsoncons/tracing_json_visitor.hpp>
#include <sstream>
#include <iostream>
#include <vector>
#include <utility>
#include <ctime>
#include <fstream>
#include <catch/catch.hpp>

using namespace jsoncons;

TEST_CASE("Test cyrillic.json")
{
    std::string path = "./corelib/input/cyrillic.json";
    std::fstream is(path);
    if (!is)
    {
        std::cout << "Cannot open " << path << '\n';
    }
    REQUIRE(is);
    jsoncons::json j = jsoncons::json::parse(is);
}

TEST_CASE("test_object2")
{
json source = jsoncons::json::parse(R"(
{
    "a" : "2",
    "c" : [4,5,6]
}
)");

    std::cout << source << '\n';
}

TEST_CASE("test_object_with_three_members")
{
    std::string input = "{\"A\":\"Jane\", \"B\":\"Roe\",\"C\":10}";
    jsoncons::json val = jsoncons::json::parse(input);

    CHECK(true == val.is_object());
    CHECK(3 == val.size());
}

TEST_CASE("test_double")
{
    jsoncons::json val = jsoncons::json::parse("42.229999999999997");
}

TEST_CASE("test_array_of_integer")
{
    std::string s = "[1,2,3]";
    jsoncons::json j1 = jsoncons::json::parse(s);
    CHECK(true == j1.is_array());
    CHECK(3 == j1.size());

    std::istringstream is(s);
    jsoncons::json j2 = jsoncons::json::parse(is);
    CHECK(true == j2.is_array());
    CHECK(3 == j2.size());
}

TEST_CASE("test_skip_bom")
{
    std::string s = "\xEF\xBB\xBF[1,2,3]";
    jsoncons::json j1 = jsoncons::json::parse(s);
    CHECK(true == j1.is_array());
    CHECK(3 == j1.size());

    std::istringstream is(s);
    jsoncons::json j2 = jsoncons::json::parse(is);
    CHECK(true == j2.is_array());
    CHECK(3 == j2.size());
}

TEST_CASE("test_parse_empty_object")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("{}");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_array")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("[]");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_string")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("\"\"");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_integer")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("10");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_integer_space")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("10 ");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_double_space")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("10.0 ");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_false")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("false");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_true")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("true");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test_parse_null")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();

    static std::string s("null");

    parser.update(s.data(),s.length());
    parser.parse_some(decoder);
    parser.finish_parse(decoder);
    CHECK(parser.done());

    jsoncons::json j = decoder.get_result();
}

TEST_CASE("test incremental parsing")
{
    SECTION("array of bool")
    {
        jsoncons::json_decoder<jsoncons::json> decoder;
        json_parser parser;

        parser.reset();

        parser.update("[fal",4);
        parser.parse_some(decoder);
        CHECK_FALSE(parser.done());
        CHECK(parser.source_exhausted());
        parser.update("se]",3);
        parser.parse_some(decoder);

        parser.finish_parse(decoder);
        CHECK(parser.done());

        jsoncons::json j = decoder.get_result();
        REQUIRE(j.is_array());
        CHECK_FALSE(j[0].as<bool>());
    }
}

TEMPLATE_TEST_CASE("incremental numbers preserve leading-zero validation", "", char, wchar_t)
{
    for (const std::string text : {"[01]", "[-012]", "[0007]", "0", "-0",
                                    "[0]", "[-0]", "[0.5]", "[0e+2]", "[10]"})
    {
        const bool valid = text != "[01]" && text != "[-012]" && text != "[0007]";
        const std::basic_string<TestType> input(text.begin(), text.end());
        for (std::size_t split = 1; split <= input.size(); ++split)
        {
            INFO(text << " split at " << split);
            json_decoder<basic_json<TestType>> decoder;
            basic_json_parser<TestType> parser;
            std::error_code ec;

            parser.update(input.data(), split);
            parser.parse_some(decoder, ec);
            if (!ec && split < input.size())
            {
                parser.update(input.data() + split, input.size() - split);
                parser.parse_some(decoder, ec);
            }
            if (!ec) parser.finish_parse(decoder, ec);
            if (!ec) parser.check_done(ec);

            if (valid)
            {
                REQUIRE_FALSE(ec);
                CHECK(decoder.get_result() == basic_json<TestType>::parse(input));
            }
            else
            {
                CHECK(ec == json_errc::leading_zero);
            }
        }
    }
}

TEST_CASE("test_parser_reinitialization")
{
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_parser parser;

    parser.reset();
    parser.update("false true", 10);
    parser.finish_parse(decoder);
    CHECK(parser.done());
    CHECK_FALSE(parser.source_exhausted());
    jsoncons::json j1 = decoder.get_result();
    REQUIRE(j1.is_bool());
    CHECK_FALSE(j1.as<bool>());

    parser.reinitialize();
    parser.update("-42", 3);
    parser.finish_parse(decoder);
    CHECK(parser.done());
    CHECK(parser.source_exhausted());
    jsoncons::json j2 = decoder.get_result();
    REQUIRE(j2.is_int64());
    CHECK(j2.as<int64_t>() == -42);
}

TEST_CASE("test_diagnostics_visitor", "")
{
    SECTION("narrow char")
    {
        std::ostringstream os;
        tracing_json_visitor visitor(os, "  ");
        json_parser parser;
        std::string input(R"({"foo":[42,null]})");
        parser.update(input.data(), input.size());
        parser.finish_parse(visitor);
        std::ostringstream expected;
        expected << "visit_begin_object"  << '\n'
                 << "  visit_key:foo"     << '\n'
                 << "  visit_begin_array" << '\n'
                 << "    visit_uint64:42" << '\n'
                 << "    visit_null"      << '\n'
                 << "  visit_end_array"   << '\n'
                 << "visit_end_object"    << '\n';
        CHECK(os.str() == expected.str());
    }

    SECTION("wide char")
    {
        std::wostringstream os;
        wtracing_json_visitor visitor(os, L"  ");
        jsoncons::wjson_parser parser;
        std::wstring input(LR"({"foo":[42,null]})");
        parser.update(input.data(), input.size());
        parser.finish_parse(visitor);
        std::wostringstream expected;
        expected << L"visit_begin_object"  << '\n'
                 << L"  visit_key:foo"     << '\n'
                 << L"  visit_begin_array" << '\n'
                 << L"    visit_uint64:42" << '\n'
                 << L"    visit_null"      << '\n'
                 << L"  visit_end_array"   << '\n'
                 << L"visit_end_object"    << '\n';
        CHECK(os.str() == expected.str());
    }
}

TEST_CASE("json_parser skip space tests")
{
    SECTION("test 1")
    {
        jsoncons::json_decoder<jsoncons::json> decoder;
        json_parser parser;
        
        std::string line1 = "[false\r";
        std::string line2 = ",true]";

        parser.update(line1.data(), line1.size());
        parser.parse_some(decoder);
        CHECK_FALSE(parser.done());
        CHECK(parser.source_exhausted());
        parser.update(line2.data(), line2.size());
        parser.parse_some(decoder);
        
        //std::cout << "position:" << parser.position() << "line:" << parser.line() << "column:" << parser.column() << "\n";
        
        CHECK(12 == parser.position());
        CHECK(2 == parser.line());
        CHECK(7 == parser.column());
    }
    SECTION("test 2")
    {
        jsoncons::json_decoder<jsoncons::json> decoder;
        json_parser parser;

        std::string line1 = "[false\r";
        std::string line2 = "\n,true]";

        parser.update(line1.data(), line1.size());
        parser.parse_some(decoder);
        CHECK_FALSE(parser.done());
        CHECK(parser.source_exhausted());
        parser.update(line2.data(), line2.size());
        parser.parse_some(decoder);

        //std::cout << "position:" << parser.position() << "line:" << parser.line() << "column:" << parser.column() << "\n";

        CHECK(13 == parser.position());
        CHECK(2 == parser.line());
        CHECK(7 == parser.column());
    }
    SECTION("test 3")
    {
        jsoncons::json_decoder<jsoncons::json> decoder;
        json_parser parser;

        std::string line1 = "[false\n";
        std::string line2 = ",true]";

        parser.update(line1.data(), line1.size());
        parser.parse_some(decoder);
        CHECK_FALSE(parser.done());
        CHECK(parser.source_exhausted());
        parser.update(line2.data(), line2.size());
        parser.parse_some(decoder);

        //std::cout << "position:" << parser.position() << "line:" << parser.line() << "column:" << parser.column() << "\n";

        CHECK(12 == parser.position());
        CHECK(2 == parser.line());
        CHECK(7 == parser.column());
    }
}

