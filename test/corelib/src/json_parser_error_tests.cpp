// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <jsoncons/json_encoder.hpp>
#include <jsoncons/json_reader.hpp>
#include <catch/catch.hpp>
#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <iostream>

using namespace jsoncons;

void test_parse_error(const std::string& text, const std::error_code& ec)
{
    REQUIRE_THROWS(jsoncons::json::parse(text));
    JSONCONS_TRY
    {
        jsoncons::json::parse(text);        
    }
    JSONCONS_CATCH (const ser_error& e)
    {
        if (e.code() != ec)
        {
            std::cout << text << '\n';
            std::cout << e.code().value() << " " << e.what() << '\n'; 
        }
        CHECK(ec == e.code());
    }
}

void test_parse_ec(const std::string& text, const std::error_code& expected)
{
    std::error_code ec;

    std::istringstream is(text);
    jsoncons::json_decoder<jsoncons::json> decoder;
    json_stream_reader reader(is,decoder);

    reader.read(ec);
    //std::cerr << text << '\n';
    //std::cerr << ec.message() 
    //          << " at line " << reader.line() 
    //          << " and column " << reader.column() << '\n';

    CHECK(ec);
    CHECK(expected == ec);
}

TEST_CASE("test_parse_missing_separator")
{
    std::string jtext = R"({"field1"{}})";    

    test_parse_error(jtext, jsoncons::json_errc::expected_colon);
    test_parse_ec(jtext, jsoncons::json_errc::expected_colon);
}

TEST_CASE("test_invalid_value")
{
    std::string jtext = R"({"field1":ru})";    

    test_parse_error(jtext,jsoncons::json_errc::expected_value);
    test_parse_ec(jtext, jsoncons::json_errc::expected_value);
}


TEST_CASE("test_unexpected_end_of_file")
{
    std::string jtext = R"({"field1":{})";    

    test_parse_error(jtext, jsoncons::json_errc::unexpected_eof);
    test_parse_ec(jtext, jsoncons::json_errc::unexpected_eof);
}

TEST_CASE("test_value_not_found")
{
    std::string jtext = R"({"name":})";    

    test_parse_error(jtext, jsoncons::json_errc::expected_value);
    test_parse_ec(jtext, jsoncons::json_errc::expected_value);
}

TEST_CASE("test_escaped_characters")
{
    std::string input("[\"\\n\\b\\f\\r\\t\"]");
    std::string expected("\n\b\f\r\t");

    jsoncons::json o = jsoncons::json::parse(input);
    CHECK(expected == o[0].as<std::string>());
}


TEST_CASE("test_expected_colon")
{
    test_parse_error("{\"name\" 10}", jsoncons::json_errc::expected_colon);
    test_parse_error("{\"name\" true}", jsoncons::json_errc::expected_colon);
    test_parse_error("{\"name\" false}", jsoncons::json_errc::expected_colon);
    test_parse_error("{\"name\" null}", jsoncons::json_errc::expected_colon);
    test_parse_error("{\"name\" \"value\"}", jsoncons::json_errc::expected_colon);
    test_parse_error("{\"name\" {}}", jsoncons::json_errc::expected_colon);
    test_parse_error("{\"name\" []}", jsoncons::json_errc::expected_colon);
}

TEST_CASE("test_expected_key")
{
    test_parse_error("{10}", jsoncons::json_errc::expected_key);
    test_parse_error("{true}", jsoncons::json_errc::expected_key);
    test_parse_error("{false}", jsoncons::json_errc::expected_key);
    test_parse_error("{null}", jsoncons::json_errc::expected_key);
    test_parse_error("{{}}", jsoncons::json_errc::expected_key);
    test_parse_error("{[]}", jsoncons::json_errc::expected_key);
}

TEST_CASE("test_expected_value")
{
    test_parse_error("[tru]", jsoncons::json_errc::invalid_value);
    test_parse_error("[fa]", jsoncons::json_errc::invalid_value);
    test_parse_error("[n]", jsoncons::json_errc::invalid_value);
}

TEST_CASE("test_parse_primitive_pass")
{
    jsoncons::json val;
    CHECK_NOTHROW((val=json::parse("null")));
    CHECK(val == jsoncons::json::null());
    CHECK_NOTHROW((val=json::parse("false")));
    CHECK(val == jsoncons::json(false));
    CHECK_NOTHROW((val=json::parse("true")));
    CHECK(val == jsoncons::json(true));
    CHECK_NOTHROW((val=json::parse("10")));
    CHECK(val == jsoncons::json(10));
    CHECK_NOTHROW((val=json::parse("1.999")));
    CHECK(val == jsoncons::json(1.999));
    CHECK_NOTHROW((val=json::parse("\"string\"")));
    CHECK(val == jsoncons::json("string"));
}

TEST_CASE("test_parse_empty_structures")
{
    jsoncons::json val;
    CHECK_NOTHROW((val=json::parse("{}")));
    CHECK_NOTHROW((val=json::parse("[]")));
    CHECK_NOTHROW((val=json::parse("{\"object\":{},\"array\":[]}")));
    CHECK_NOTHROW((val=json::parse("[[],{}]")));
}

TEST_CASE("test_parse_primitive_fail")
{
    test_parse_error("null {}", jsoncons::json_errc::extra_character);
    test_parse_error("n ", jsoncons::json_errc::invalid_value);
    test_parse_error("nu ", jsoncons::json_errc::invalid_value);
    test_parse_error("nul ", jsoncons::json_errc::invalid_value);
    test_parse_error("false {}", jsoncons::json_errc::extra_character);
    test_parse_error("fals ", jsoncons::json_errc::invalid_value);
    test_parse_error("true []", jsoncons::json_errc::extra_character);
    test_parse_error("tru ", jsoncons::json_errc::invalid_value);
    test_parse_error("10 {}", jsoncons::json_errc::extra_character);
    test_parse_error("1a ", jsoncons::json_errc::extra_character);
    test_parse_error("1.999 []", jsoncons::json_errc::extra_character);
    test_parse_error("1e0-1", jsoncons::json_errc::extra_character);
    test_parse_error("\"string\"{}", jsoncons::json_errc::extra_character);
    test_parse_error("\"string\"[]", jsoncons::json_errc::extra_character);
}

TEST_CASE("test_multiple")
{
    std::string in="{\"a\":1,\"b\":2,\"c\":3}{\"a\":4,\"b\":5,\"c\":6}";
    //std::cout << in << '\n';

    std::istringstream is(in);

    jsoncons::json_decoder<jsoncons::json> decoder;
    json_stream_reader reader(is,decoder);

    REQUIRE_FALSE(reader.eof());
    reader.read_next();
    CHECK_FALSE(reader.eof());
    jsoncons::json val = decoder.get_result();
    CHECK(1 == val["a"].as<int>());

    REQUIRE_FALSE(reader.eof());
    reader.read_next();
    CHECK(reader.eof());
    jsoncons::json val2 = decoder.get_result();
    CHECK(4 == val2["a"].as<int>());
}

TEST_CASE("test_uinteger_overflow")
{
    uint64_t m = (std::numeric_limits<uint64_t>::max)();
    std::string s1 = std::to_string(m);
    std::string s2 = s1;
    s2.push_back('0');
    
    jsoncons::json j1 =  jsoncons::json::parse(s1);
    CHECK(j1.is_uint64());
    CHECK(m == j1.as<uint64_t>());

    jsoncons::json j2 =  jsoncons::json::parse(s2);
    CHECK_FALSE(j2.is_uint64());
    CHECK(j2.is<jsoncons::bigint>());
    CHECK(s2 == j2.as<std::string>());
}
TEST_CASE("test_negative_integer_overflow")
{
    int64_t m = (std::numeric_limits<int64_t>::lowest)();
    std::string s1 = std::to_string(m);
    std::string s2 = s1;
    s2.push_back('0');
    
    jsoncons::json j1 =  jsoncons::json::parse(s1);
    CHECK(m == j1.as<int64_t>());

    jsoncons::json j2 =  jsoncons::json::parse(s2);
    CHECK_FALSE(j2.is_int64());
    CHECK(j2.is_bignum());
    CHECK(s2 == j2.as<std::string>());
}

TEST_CASE("test_positive_integer_overflow")
{
    int64_t m = (std::numeric_limits<int64_t>::max)();
    std::string s1 = std::to_string(m);
    std::string s2 = s1;
    s2.push_back('0');

    jsoncons::json j1 =  jsoncons::json::parse(s1);
    CHECK(m == j1.as<int64_t>());

    jsoncons::json j2 =  jsoncons::json::parse(s2);
    CHECK_FALSE(j2.is_int64());
    CHECK(j2.is<jsoncons::bigint>());
    CHECK(s2 == j2.as<std::string>());
}

TEST_CASE("test json_parser errors")
{
    SECTION("empty string")
    {
        std::vector<std::string> vec{ "", "  ", "  \t  ", " \n "};
        for (const auto& str : vec)
        {
            jsoncons::json_string_reader reader(str);
            std::error_code ec;
            reader.read(ec);
            reader.check_done();
            CHECK(ec == json_errc::unexpected_eof);
        }
    }
}

TEST_CASE("test_unpaired_codepoint_escapes")
{
    SECTION("lone low surrogate")
    {
        test_parse_error("[\"\\udc00\"]", jsoncons::json_errc::illegal_surrogate_value);
        test_parse_ec("[\"\\udc00abc\"]", jsoncons::json_errc::illegal_surrogate_value);
    }

    SECTION("high surrogate not followed by a low surrogate")
    {
        test_parse_error("[\"\\ud800\\u0041\"]", jsoncons::json_errc::unpaired_high_surrogate);
        test_parse_ec("[\"\\ud800\\ud800\"]", jsoncons::json_errc::unpaired_high_surrogate);
    }

    SECTION("surrogate pair")
    {
        jsoncons::json j = jsoncons::json::parse("[\"\\ud834\\udd1e\"]");
        CHECK(std::string("\xf0\x9d\x84\x9e") == j[0].as<std::string>());
    }
}
