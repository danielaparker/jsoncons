// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h"
#endif

#include <jsoncons_ext/cbor/cbor.hpp>
#include <jsoncons_ext/cbor/cbor_reader.hpp>

#include <jsoncons/json.hpp>

#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <limits>
#include <iostream>
#include <catch/catch.hpp>

namespace cbor = jsoncons::cbor;

namespace {

void expect_bigdec(
    const jsoncons::bigdec& actual,
    const char* expectedMantissa,
    int64_t expectedScale)
{
    CHECK(actual.unscaled().to_string() == expectedMantissa);
    CHECK(actual.scale() == expectedScale);

    if (actual.scale() != expectedScale)
    {
        std::cout << "actual: " << actual << ", expectedMantissa: " << expectedMantissa << ", actualScale: " << actual.scale() << ", expectedScale: " << expectedScale << "\n";
    }
}

void expect_bigdec(
    const jsoncons::bigdec& b,
    const char* expectedMantissa,
    int64_t expectedScale,
    const char* expectedStr)
{
    CHECK(b.unscaled().to_string() == expectedMantissa);
    CHECK(b.scale() == expectedScale);
    std::string str;
    append_to_string(b, str); 
    CHECK(str == expectedStr);

    if (b.scale() != expectedScale || str != expectedStr)
    {
        std::cout << "bigdec: " << b << ", expectedMantissa: " << expectedMantissa << ", actualScale: " << b.scale() << ", expectedScale: " << expectedScale << ", str: " << str << "\n";
    }
}

std::error_code parse_cbor_error(const std::vector<uint8_t>& v)
{
    std::error_code ec;
    jsoncons::json_decoder<jsoncons::json> decoder;
    cbor::cbor_bytes_reader reader(v, decoder);
    reader.read(ec);

    // the stream source must agree with the bytes source
    std::string s(v.begin(), v.end());
    std::istringstream is(s);
    std::error_code stream_ec;
    jsoncons::json_decoder<jsoncons::json> stream_decoder;
    cbor::cbor_stream_reader stream_reader(is, stream_decoder);
    stream_reader.read(stream_ec);
    CHECK(stream_ec == ec);

    return ec;
}

void check_parse_cbor(const std::vector<uint8_t>& v, const jsoncons::json& expected)
{
    JSONCONS_TRY
    {
        std::error_code ec;

        jsoncons::json_decoder<jsoncons::json> decoder;
        cbor::cbor_bytes_reader reader(v, decoder);
        reader.read(ec);

        jsoncons::json result = decoder.get_result();

        if (!(result == expected))
        {
            std::cout << "v: ";
            for (auto b : v)
            {
                std::cout << "0x" << std::hex << (int)b;
            }
            std::cout << "\n";
            std::cout << "result: " << result << "\n";
            std::cout << "expected: " << expected << "\n";
        }

        REQUIRE(result == expected);
        CHECK(result.tag() == expected.tag());

        std::string s;
        for (auto c : v)
        {
            s.push_back(c);
        }
        std::istringstream is(s);
        auto j2 = cbor::decode_cbor<jsoncons::json>(is);
        REQUIRE(j2 == expected);
    }
    JSONCONS_CATCH (const std::exception& e)
    {
        std::cout << e.what() << '\n';
        std::cout << expected.to_string() << '\n';
    }
}

} // namespace

TEST_CASE("test_cbor_parsing")
{
    // unsigned integer
    check_parse_cbor({0x00},jsoncons::json(0U));
    check_parse_cbor({0x01},jsoncons::json(1U));
    check_parse_cbor({0x0a},jsoncons::json(10U));
    check_parse_cbor({0x17},jsoncons::json(23U));
    check_parse_cbor({0x18,0x18},jsoncons::json(24U));
    check_parse_cbor({0x18,0xff},jsoncons::json(255U));
    check_parse_cbor({0x19,0x01,0x00},jsoncons::json(256U));
    check_parse_cbor({0x19,0xff,0xff},jsoncons::json(65535U));
    check_parse_cbor({0x1a,0,1,0x00,0x00},jsoncons::json(65536U));
    check_parse_cbor({0x1a,0xff,0xff,0xff,0xff},jsoncons::json(4294967295U));
    check_parse_cbor({0x1b,0,0,0,1,0,0,0,0},jsoncons::json(4294967296U));
    check_parse_cbor({0x1b,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff},jsoncons::json((std::numeric_limits<uint64_t>::max)()));

    // positive signed integer
    check_parse_cbor({0x00},jsoncons::json(0));
    check_parse_cbor({0x01},jsoncons::json(1));
    check_parse_cbor({0x0a},jsoncons::json(10));
    check_parse_cbor({0x17},jsoncons::json(23));
    check_parse_cbor({0x18,0x18},jsoncons::json(24));
    check_parse_cbor({0x18,0xff},jsoncons::json(255));
    check_parse_cbor({0x19,0x01,0x00},jsoncons::json(256));
    check_parse_cbor({0x19,0xff,0xff},jsoncons::json(65535));
    check_parse_cbor({0x1a,0,1,0x00,0x00},jsoncons::json(65536));
    check_parse_cbor({0x1a,0xff,0xff,0xff,0xff},jsoncons::json(4294967295));
    check_parse_cbor({0x1b,0,0,0,1,0,0,0,0},jsoncons::json(4294967296));
    check_parse_cbor({0x1b,0x7f,0xff,0xff,0xff,0xff,0xff,0xff,0xff},jsoncons::json((std::numeric_limits<int64_t>::max)()));
    // negative integers
    check_parse_cbor({0x20},jsoncons::json(-1));
    check_parse_cbor({0x21},jsoncons::json(-2));
    check_parse_cbor({0x37},jsoncons::json(-24));
    check_parse_cbor({0x38,0x18},jsoncons::json(-25));
    check_parse_cbor({0x38,0xff},jsoncons::json(-256));
    check_parse_cbor({0x39,0x01,0x00},jsoncons::json(-257));
    check_parse_cbor({0x39,0xff,0xff},jsoncons::json(-65536));
    check_parse_cbor({0x3a,0,1,0x00,0x00},jsoncons::json(-65537));

    check_parse_cbor({0x3a,0xff,0xff,0xff,0xff},jsoncons::json(-4294967296));
    check_parse_cbor({0x3b,0,0,0,1,0,0,0,0},jsoncons::json(-4294967297));

    // null, undefined, true, false
    check_parse_cbor({0xf6},jsoncons::json::null());
    check_parse_cbor({0xf7},jsoncons::json{jsoncons::null_type(), jsoncons::semantic_tag::undefined});
    check_parse_cbor({0xf5},jsoncons::json(true));
    check_parse_cbor({0xf4},jsoncons::json(false));

    // floating point
    check_parse_cbor({0xfb,0,0,0,0,0,0,0,0},jsoncons::json(0.0));
    check_parse_cbor({0xfb,0xbf,0xf0,0,0,0,0,0,0},jsoncons::json(-1.0));
    check_parse_cbor({0xfb,0xc1,0x6f,0xff,0xff,0xe0,0,0,0},jsoncons::json(-16777215.0));
    check_parse_cbor({0xfa,0xcb,0x7f,0xff,0xff},jsoncons::json(-16777215.0));

    // byte string
    std::vector<uint8_t> v;
    check_parse_cbor({0x40},jsoncons::json(jsoncons::byte_string_view(v)));
    v = {' '};
    check_parse_cbor({0x41,' '},jsoncons::json(jsoncons::byte_string_view(v)));
    v = {0};
    check_parse_cbor({0x41,0},jsoncons::json(jsoncons::byte_string_view(v)));
    v = {'H','e','l','l','o'};
    check_parse_cbor({0x45,'H','e','l','l','o'},jsoncons::json(jsoncons::byte_string_view(v)));
    v = {'1','2','3','4','5','6','7','8','9','0','1','2','3','4','5','6','7','8','9','0','1','2','3','4'};
    check_parse_cbor({0x58,0x18,'1','2','3','4','5','6','7','8','9','0','1','2','3','4','5','6','7','8','9','0','1','2','3','4'},
                 jsoncons::json(jsoncons::byte_string_view(v)));

    // string
    check_parse_cbor({0x60},jsoncons::json(""));
    check_parse_cbor({0x61,' '},jsoncons::json(" "));
    check_parse_cbor({0x78,0x18,'1','2','3','4','5','6','7','8','9','0','1','2','3','4','5','6','7','8','9','0','1','2','3','4'},
                 jsoncons::json("123456789012345678901234"));

    // byte strings with undefined length
    check_parse_cbor({0x5f,0xff}, jsoncons::json(jsoncons::byte_string()));
    check_parse_cbor({0x5f,0x40,0xff}, jsoncons::json(jsoncons::byte_string()));
    check_parse_cbor({0x5f,0x40,0x40,0xff}, jsoncons::json(jsoncons::byte_string()));

    check_parse_cbor({0x5f,0x43,'H','e','l',0x42,'l','o',0xff}, jsoncons::json(jsoncons::byte_string({'H','e','l','l','o'})));
    check_parse_cbor({0x5f,0x41,'H',0x41,'e',0x41,'l',0x41,'l',0x41,'o',0xff}, jsoncons::json(jsoncons::byte_string({'H','e','l','l','o'})));
    check_parse_cbor({0x5f,0x41,'H',0x41,'e',0x40,0x41,'l',0x41,'l',0x41,'o',0xff}, jsoncons::json(jsoncons::byte_string({'H','e','l','l','o'})));

    // text strings with undefined length

    //check_parse_cbor({0x7f,0x7f,0x65,'H','e','l','l','o',0x7f,0x61,' ',0x60,0xff,0x65,'W','o','r','l','d',0xff,0xff},jsoncons::json("Hello World"));

    check_parse_cbor({0x7f,0xff}, jsoncons::json(""));

    check_parse_cbor({0x7f,0x60,0xff}, jsoncons::json(""));
    check_parse_cbor({0x7f,0x60,0x60,0xff}, jsoncons::json(""));
    check_parse_cbor({0x7f,0x63,'H','e','l',0x62,'l','o',0xff}, jsoncons::json("Hello"));
    check_parse_cbor({0x7f,0x61,'H',0x61,'e',0x61,'l',0x61,'l',0x61,'o',0xff}, jsoncons::json("Hello"));
    check_parse_cbor({0x7f,0x61,'H',0x61,'e',0x61,'l',0x60,0x61,'l',0x61,'o',0xff}, jsoncons::json("Hello"));

    SECTION ("arrays with definite length")
    {
        check_parse_cbor({0x80}, jsoncons::json(jsoncons::json_array_arg));
        check_parse_cbor({0x81,'\0'},jsoncons::json::parse("[0]"));
        check_parse_cbor({0x82,'\0','\0'}, jsoncons::json(jsoncons::json_array_arg, {0,0}));
        check_parse_cbor({0x82,0x81,'\0','\0'}, jsoncons::json::parse("[[0],0]"));
        check_parse_cbor({0x81,0x65,'H','e','l','l','o'},jsoncons::json::parse("[\"Hello\"]"));

        check_parse_cbor({0x83,0x01,0x82,0x02,0x03,0x82,0x04,0x05},jsoncons::json::parse("[1, [2, 3], [4, 5]]"));
        check_parse_cbor({0x82,
                       0x7f,0xff,
                       0x7f,0xff},
                      jsoncons::json::parse("[\"\",\"\"]"));

        check_parse_cbor({0x82,
                       0x5f,0xff,
                       0x5f,0xff},
                       jsoncons::json(jsoncons::json_array_arg, {jsoncons::json(jsoncons::byte_string()),jsoncons::json(jsoncons::byte_string())}));
    }

    SECTION("arrays with indefinite length")
    {
        //check_parse_cbor({0x9f,0xff}, jsoncons::json(jsoncons::json_array_arg));
        check_parse_cbor({0x9f,0x9f,0xff,0xff},jsoncons::json::parse("[[]]"));

        check_parse_cbor({0x9f,0x01,0x82,0x02,0x03,0x9f,0x04,0x05,0xff,0xff},jsoncons::json::parse("[1, [2, 3], [4, 5]]"));
        check_parse_cbor({0x9f,0x01,0x82,0x02,0x03,0x82,0x04,0x05,0xff},jsoncons::json::parse("[1, [2, 3], [4, 5]]"));

        check_parse_cbor({0x83,0x01,0x82,0x02,0x03,0x9f,0x04,0x05,0xff},jsoncons::json::parse("[1, [2, 3], [4, 5]]"));
        check_parse_cbor({0x83,             // Array of length 3
                           0x01,         // 1
                               0x9f,     // Start indefinite-length array
                                  0x02,  // 2
                                  0x03,  // 3
                                  0xff,  // "break"
                                0x82,    // Array of length 2
                                  0x04,  // 4
                                  0x05}, // 5
                      jsoncons::json::parse("[1, [2, 3], [4, 5]]"));

    }

    // big float

    check_parse_cbor({0xc5, // Tag 5 
                     0x82, // Array of length 2
                       0x21, // -2 
                         0x19, 0x6a, 0xb3 // 27315 
                  },jsoncons::json("6828.75", jsoncons::semantic_tag::bigdec));

    SECTION("maps with definite length")
    {
        //check_parse_cbor({0xa0}, jsoncons::json(jsoncons::json_object_arg));
        check_parse_cbor({0xa1,0x62,'o','c',0x81,'\0'}, jsoncons::json::parse("{\"oc\": [0]}"));
        //check_parse_cbor({0xa1,0x62,'o','c',0x84,'\0','\1','\2','\3'}, jsoncons::json::parse("{\"oc\": [0, 1, 2, 3]}"));
    }
    SECTION("maps with indefinite length")
    {
        check_parse_cbor({0xbf,0xff}, jsoncons::json(jsoncons::json_object_arg));
        check_parse_cbor({0xbf,0x64,'N','a','m','e',0xbf,0xff,0xff},jsoncons::json::parse("{\"Name\":{}}"));

        check_parse_cbor({0xbf,                       // Start indefinite-length map
                           0x63,                   // First key, UTF-8 string length 3
                               0x46,0x75,0x6e,     // "Fun"
                           0xf5,                   // First value, true
                               0x63,               // Second key, UTF-8 string length 3
                                   0x41,0x6d,0x74, // "Amt"
                           0x21,                   // -2
                               0xff},              // "break"
                      jsoncons::json::parse("{\"Fun\": true, \"Amt\": -2}"));
        check_parse_cbor({0xbf,                       // Start indefinite-length map
                           0x21,                   // First key, -2
                           0xf5,                   // First value, true
                               0xf5,               // Second key, UTF-8 string length 3
                           0x21,                   // -2
                               0xff},              // "break"
                      jsoncons::json::parse("{\"-2\": true, \"true\": -2}"));
    }

    SECTION("maps with non-string keys")
    {
        check_parse_cbor({0xbf,                       // Start indefinite-length map
                           0x21,                   // First key, -2
                           0xf5,                   // First value, true
                               0xf5,               // Second key, UTF-8 string length 3
                           0x21,                   // -2
                               0xff},              // "break"
                      jsoncons::json::parse("{\"-2\": true, \"true\": -2}"));
    }

    // bignum
    std::vector<uint8_t> data = { 0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
    jsoncons::bigint big;
    jsoncons::bigint::from_sign_magnitude(false, data.data(),data.size(), big);
    check_parse_cbor({0xc2,0x49,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, big);

    // datetime
    check_parse_cbor({0xc0,0x78,0x19,'2','0','1','5','-','0','5','-','0','7',' ','1','2',':','4','1',':','0','7','-','0','7',':','0','0'},
                  jsoncons::json("2015-05-07 12:41:07-07:00", jsoncons::semantic_tag::datetime));

    // seconds
    check_parse_cbor({0xc1,0x1a,0x55,0x4b,0xbf,0xd3},
                  jsoncons::json(1431027667, jsoncons::semantic_tag::epoch_second));
}

TEST_CASE("cbor decimal fraction")
{
    check_parse_cbor({0xc4, // Tag 4
                   0x82, // Array of length 2
                   0x21, // -2
                   0x19,0x6a,0xb3 // 27315
                   },
                  jsoncons::json("273.15", jsoncons::semantic_tag::bigdec));
    check_parse_cbor({0xc4, // Tag 4
                   0x82, // Array of length 2
                   0x22, // -3
                   0x19,0x6a,0xb3 // 27315
                   },
                  jsoncons::json("27.315", jsoncons::semantic_tag::bigdec));
    check_parse_cbor({0xc4, // Tag 4
                   0x82, // Array of length 2
                   0x23, // -4
                   0x19,0x6a,0xb3 // 27315
                   },
                  jsoncons::json("2.7315", jsoncons::semantic_tag::bigdec));
    check_parse_cbor({0xc4, // Tag 4
                   0x82, // Array of length 2
                   0x24, // -5
                   0x19,0x6a,0xb3 // 27315
                   },
                  jsoncons::json("0.27315", jsoncons::semantic_tag::bigdec));
    check_parse_cbor({0xc4, // Tag 4
                   0x82, // Array of length 2
                   0x25, // -6
                   0x19,0x6a,0xb3 // 27315
                   },
                  jsoncons::json("0.027315", jsoncons::semantic_tag::bigdec));

    check_parse_cbor({0xc4, // Tag 4
                   0x82, // Array of length 2
                   0x04, // 4
                   0x19,0x6a,0xb3 // 27315
                   },
                  jsoncons::json("273150000.0", jsoncons::semantic_tag::bigdec));
}

TEST_CASE("test_decimal_as_string")
{
    SECTION("-2 27315")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x21, // -2
                                  0x19,0x6a,0xb3 // 27315
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(j.as<std::string>() == std::string("273.15"));
    }
    SECTION("-6 27315")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x25, // -6
                                  0x19,0x6a,0xb3 // 27315
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(j.as<std::string>() == std::string("0.027315"));
    }
    SECTION("-5 27315")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x24, // -5
                                  0x19,0x6a,0xb3 // 27315
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(j.as<std::string>() == std::string("0.27315"));
    }
    SECTION("0 27315")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x00, // 0
                                  0x19,0x6a,0xb3 // 27315
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(std::string("27315") == j.as<std::string>());
    }
    SECTION("2 27315")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x02, // 2
                                  0x19,0x6a,0xb3 // 27315
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(std::string("2.7315e6") == j.as<std::string>());
    }
    SECTION("-2 18446744073709551616")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x21, // -2
                                  0xc2,0x49,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 // 18446744073709551616
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(std::string("184467440737095516.16") == j.as<std::string>());
    }
    SECTION("-2 -65537")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x21, // -2
                                  0x3a,0,1,0x00,0x00 // -65537
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(j.as<std::string>() == std::string("-655.37"));
    }
    SECTION("-5 -65537")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x24, // -5
                                  0x3a,0,1,0x00,0x00 // -65537
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(j.as<std::string>() == std::string("-0.65537"));
    }
    SECTION("-6 -65537")
    {
        std::vector<uint8_t> v = {0xc4, // Tag 4,
                                  0x82, // Array of length 2
                                  0x25, // -6
                                  0x3a,0,1,0x00,0x00 // -65537
                                  };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        CHECK(j.as<std::string>() == std::string("-0.065537"));
    }
}

TEST_CASE("Compare CBOR packed item and jsoncons item")
{
    std::vector<uint8_t> bytes;
    cbor::cbor_bytes_encoder encoder(bytes);
    encoder.begin_array(); // indefinite length outer array
    encoder.string_value("foo");
    encoder.byte_string_value(jsoncons::byte_string{'b','a','r'});
    encoder.string_value("-18446744073709551617", jsoncons::semantic_tag::bigint);
    encoder.string_value("-273.15", jsoncons::semantic_tag::bigdec);
    encoder.string_value("273.15", jsoncons::semantic_tag::bigdec);
    encoder.string_value("18446744073709551616.15", jsoncons::semantic_tag::bigdec);
    encoder.string_value("-18446744073709551617.15", jsoncons::semantic_tag::bigdec);
    encoder.string_value("2018-10-19 12:41:07-07:00", jsoncons::semantic_tag::datetime) ;
    encoder.int64_value(1431027667, jsoncons::semantic_tag::epoch_second);
    encoder.int64_value(-1431027667, jsoncons::semantic_tag::epoch_second);
    encoder.double_value(1431027667.5, jsoncons::semantic_tag::epoch_second);
    encoder.end_array();
    encoder.flush();

    jsoncons::json expected(jsoncons::json_array_arg);
    expected.emplace_back("foo");
    expected.emplace_back(jsoncons::byte_string{ 'b','a','r' });
    expected.emplace_back("-18446744073709551617", jsoncons::semantic_tag::bigint);
    expected.emplace_back("-273.15", jsoncons::semantic_tag::bigdec);
    expected.emplace_back("273.15", jsoncons::semantic_tag::bigdec);
    expected.emplace_back("1.844674407370955161615e+19", jsoncons::semantic_tag::bigdec);
    expected.emplace_back("-1.844674407370955161715e+19", jsoncons::semantic_tag::bigdec);
    expected.emplace_back("2018-10-19 12:41:07-07:00", jsoncons::semantic_tag::datetime);
    expected.emplace_back(1431027667, jsoncons::semantic_tag::epoch_second);
    expected.emplace_back(-1431027667, jsoncons::semantic_tag::epoch_second);
    expected.emplace_back(1431027667.5, jsoncons::semantic_tag::epoch_second);

    auto j = cbor::decode_cbor<jsoncons::json>(bytes);

    REQUIRE(expected == j);
    for (std::size_t i = 0; i < j.size(); ++i)
    {
        CHECK(j[i].tag() == expected[i].tag()); 
    }
}

TEST_CASE("CBOR stringref tag 1")
{
    std::vector<uint8_t> v = {0xd9,0x01,0x00, // tag(256)
                                0x83, // array(3)
                                   0xa3, // map(3)
                                      0x44, // bytes(4)
                                         0x72,0x61,0x6e,0x6b, // "rank"
                                      0x04, // unsigned(4)
                                      0x45, // bytes(5)
                                         0x63,0x6f,0x75,0x6e,0x74, // "count"
                                      0x19,0x01,0xa1, // unsigned(417)
                                      0x44, // bytes(4)
                                         0x6e,0x61,0x6d,0x65, // "name"
                                      0x48, // bytes(8)
                                         0x43,0x6f,0x63,0x6b,0x74,0x61,0x69,0x6c, // "Cocktail"
                                   0xa3, // map(3)
                                      0xd8,0x19, // tag(25)
                                         0x02, // unsigned(2)
                                      0x44, // bytes(4)
                                         0x42,0x61,0x74,0x68, // "Bath"
                                      0xd8,0x19, // tag(25)
                                         0x01, // unsigned(1)
                                      0x19,0x01,0x38, // unsigned(312)
                                      0xd8,0x19, // tag(25)
                                         0x00, // unsigned(0)
                                      0x04, // unsigned(4)
                                   0xa3, // map(3)
                                      0xd8,0x19, // tag(25)
                                         0x02, // unsigned(2)
                                      0x44, // bytes(4)
                                         0x46,0x6f,0x6f,0x64, // "Food"
                                      0xd8,0x19, // tag(25)
                                         0x01, // unsigned(1)
                                      0x19,0x02,0xb3, // unsigned(691)
                                      0xd8,0x19, // tag(25)
                                         0x00, // unsigned(0)
                                      0x04 // unsigned(4)
    };

    SECTION("decode")
    {
        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        //std::cout << pretty_print(j) << "\n";

        {
            auto it = j[0].object_range().begin();
            std::string key1;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key1);
            CHECK(key1 == std::string("rank"));
            ++it;
            std::string key2;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key2);
            CHECK(key2 == std::string("count"));
            ++it;
            std::string key3;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key3);
            CHECK(key3 == std::string("name"));
        }
        {
            auto it = j[1].object_range().begin();
            std::string key3;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key3);
            CHECK(key3 == std::string("name"));
            ++it;
            std::string key2;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key2);
            CHECK(key2 == std::string("count"));
            ++it;
            std::string key1;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key1);
            CHECK(key1 == std::string("rank"));
        }
        {
            auto it = j[2].object_range().begin();
            std::string key3;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key3);
            CHECK(key3 == std::string("name"));
            ++it;
            std::string key2;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key2);
            CHECK(key2 == std::string("count"));
            ++it;
            std::string key1;
            jsoncons::base64url_to_bytes(it->key().begin(),it->key().end(),key1);
            CHECK(key1 == std::string("rank"));
        }
    }
}

TEST_CASE("CBOR stringref tag 2")
{
        std::vector<uint8_t> v = {0xd9, 0x01, 0x00,           // tag(256)
         0x98, 0x20,          // array(32)
         0x41,          // bytes(1)
            0x31,       // "1"
         0x43,          // bytes(3)
            0x32,0x32,0x32,   // "222"
         0x43,          // bytes(3)
            0x33,0x33,0x33,   // "333"
         0x41,          // bytes(1)
            0x34,       // "4"
         0x43,          // bytes(3)
            0x35,0x35,0x35,   // "555"
         0x43,          // bytes(3)
            0x36,0x36,0x36,   // "666"
         0x43,          // bytes(3)
            0x37,0x37,0x37,   // "777"
         0x43,          // bytes(3)
            0x38,0x38,0x38,   // "888"
         0x43,          // bytes(3)
            0x39,0x39,0x39,   // "999"
         0x43,          // bytes(3)
            0x61,0x61,0x61,   // "aaa"
         0x43,          // bytes(3)
            0x62,0x62,0x62,   // "bbb"
         0x43,          // bytes(3)
            0x63,0x63,0x63,   // "ccc"
         0x43,          // bytes(3)
            0x64,0x64,0x64,   // "ddd"
         0x43,          // bytes(3)
            0x65,0x65,0x65,   // "eee"
         0x43,          // bytes(3)
            0x66,0x66,0x66,   // "fff"
         0x43,          // bytes(3)
            0x67,0x67,0x67,   // "ggg"
         0x43,          // bytes(3)
            0x68,0x68,0x68,   // "hhh"
         0x43,          // bytes(3)
            0x69,0x69,0x69,   // "iii"
         0x43,          // bytes(3)
            0x6a,0x6a,0x6a,   // "jjj"
         0x43,          // bytes(3)
            0x6b,0x6b,0x6b,   // "kkk"
         0x43,          // bytes(3)
            0x6c,0x6c,0x6c,   // "lll"
         0x43,          // bytes(3)
            0x6d,0x6d,0x6d,   // "mmm"
         0x43,          // bytes(3)
            0x6e,0x6e,0x6e,   // "nnn"
         0x43,          // bytes(3)
            0x6f,0x6f,0x6f,   // "ooo"
         0x43,          // bytes(3)
            0x70,0x70,0x70,   // "ppp"
         0x43,          // bytes(3)
            0x71,0x71,0x71,   // "qqq"
         0x43,          // bytes(3)
            0x72,0x72,0x72,   // "rrr"
         0xd8, 0x19,       // tag(25)
            0x01,       // unsigned(1)
         0x44,          // bytes(4)
            0x73,0x73,0x73,0x73, // "ssss"
         0xd8, 0x19,       // tag(25)
            0x17,       // unsigned(23)
         0x43,          // bytes(3)
            0x72,0x72,0x72,   // "rrr"
         0xd8, 0x19,       // tag(25)
            0x18, 0x18    // unsigned(24)
        };

        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        
        jsoncons::byte_string bytes = j[0].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("1"));
        
        bytes = j[1].as<jsoncons::byte_string>(); // 0
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("222"));
        
        bytes = j[2].as<jsoncons::byte_string>(); // 1
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("333"));
        
        bytes = j[3].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("4"));
        
        bytes = j[4].as<jsoncons::byte_string>(); // 2
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("555"));
        
        bytes = j[5].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("666"));
        
        bytes = j[6].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("777"));
        
        bytes = j[7].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("888"));
        
        bytes = j[8].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("999"));

        bytes = j[9].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("aaa"));

        bytes = j[10].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("bbb"));

        bytes = j[11].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("ccc"));

        bytes = j[12].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("ddd"));

        bytes = j[13].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("eee"));

        bytes = j[14].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("fff"));

        bytes = j[15].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("ggg"));

        bytes = j[16].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("hhh"));

        bytes = j[17].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("iii"));

        bytes = j[18].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("jjj"));

        bytes = j[19].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("kkk"));

        bytes = j[20].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("lll"));

        bytes = j[21].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("mmm"));

        bytes = j[22].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("nnn"));

        bytes = j[23].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("ooo"));

        bytes = j[24].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("ppp"));

        bytes = j[25].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("qqq"));

        bytes = j[26].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("rrr"));

        bytes = j[27].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("333"));

        bytes = j[28].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("ssss"));

        bytes = j[29].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("qqq"));

        bytes = j[30].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("rrr"));

        bytes = j[31].as<jsoncons::byte_string>();
        CHECK(std::string(bytes.begin(),bytes.end()) == std::string("ssss"));
}

TEST_CASE("CBOR stringref tag 3")
{
    std::vector<uint8_t> v = {0xd9,0x01,0x00, // tag(256)
      0x85,                 // array(5)
         0x63,              // text(3)
            0x61,0x61,0x61, // "aaa"
         0xd8, 0x19,        // tag(25)
            0x00,           // unsigned(0)
         0xd9, 0x01,0x00,   // tag(256)
            0x83,           // array(3)
               0x63,        // text(3)
                  0x62,0x62,0x62, // "bbb"
               0x63,        // text(3)
                  0x61,0x61,0x61, // "aaa"
               0xd8, 0x19,  // tag(25)
                  0x01,     // unsigned(1)
         0xd9, 0x01,0x00,   // tag(256)
            0x82,           // array(2)
               0x63,        // text(3)
                  0x63,0x63,0x63, // "ccc"
               0xd8, 0x19,  // tag(25)
                  0x00,     // unsigned(0)
         0xd8, 0x19,        // tag(25)
            0x00           // unsigned(0)
    };

    auto j = cbor::decode_cbor<jsoncons::json>(v);

    jsoncons::json expected = jsoncons::json::parse(R"(
        ["aaa","aaa",["bbb","aaa","aaa"],["ccc","ccc"],"aaa"]
    )");

    CHECK(expected == j);
}

TEST_CASE("cbor truncated multibyte heads are rejected")
{
    SECTION("truncated integer arguments")
    {
        CHECK(parse_cbor_error({0x19,0x01}) == cbor::cbor_errc::unexpected_eof);           // uint16
        CHECK(parse_cbor_error({0x1a,0xff}) == cbor::cbor_errc::unexpected_eof);           // uint32
        CHECK(parse_cbor_error({0x1a,0xff,0xff,0xff}) == cbor::cbor_errc::unexpected_eof);
        CHECK(parse_cbor_error({0x1b,0x01,0x02}) == cbor::cbor_errc::unexpected_eof);      // uint64
    }

    SECTION("truncated half-precision float")
    {
        CHECK(parse_cbor_error({0xf9,0x3c}) == cbor::cbor_errc::unexpected_eof);
    }

    SECTION("complete heads still parse")
    {
        check_parse_cbor({0x19,0x01,0x00}, jsoncons::json(256));
        check_parse_cbor({0x1a,0xff,0x00,0x00,0x00}, jsoncons::json(4278190080ULL));
        // a complete half head still reads through the same two-byte path
        jsoncons::json half = cbor::decode_cbor<jsoncons::json>(std::vector<uint8_t>{0xf9,0x3c,0x00});
        CHECK(half.as<double>() == 1.0);
    }
}

TEST_CASE("cbor indefinite length text chunks are validated individually")
{
    SECTION("a code point split across chunks is rejected")
    {
        // RFC 8949 3.2.3
        CHECK(parse_cbor_error({0x7f,0x61,0xc3,0x61,0xa9,0xff}) == cbor::cbor_errc::invalid_utf8);
    }

    SECTION("well-formed chunks are accepted")
    {
        check_parse_cbor({0x7f,0x62,0xc3,0xa9,0x61,0x61,0xff}, jsoncons::json(std::string("\xc3\xa9""a")));
    }

    SECTION("byte string chunks are not text")
    {
        check_parse_cbor({0x5f,0x41,0xc3,0xff}, jsoncons::json(jsoncons::byte_string({0xc3})));
    }
}

TEST_CASE("cbor negative integer values")
{
    SECTION("-9223372036854775808")
    {
        std::vector<uint8_t> data = {0x3b, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
        auto r = cbor::try_decode_cbor<jsoncons::json>(data);
        REQUIRE(r);
        CHECK((std::numeric_limits<int64_t>::min)() == (*r).as<int64_t>());
    }
    SECTION("-9223372036854775808")
    { 
        std::vector<uint8_t> data = {0x3b, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
        auto r = cbor::try_decode_cbor<jsoncons::json>(data);
        REQUIRE(r);
        CHECK((std::numeric_limits<int64_t>::min)() == (*r).as<int64_t>());
    }
}

TEST_CASE("cbor bigfloat tests")
{
    SECTION("trailing-zero cancellation, negative mantissas, zero, and both exponent directions")
    {
        jsoncons::bigdec value;
        std::error_code ec;

        cbor::from_cbor_bigfloat(jsoncons::bigint(7), -3, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(value, "875", 3);

        cbor::from_cbor_bigfloat(jsoncons::bigint(12), -3, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "15", 1
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(-12), -3, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "-15", 1
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(1), 0, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "1", 0
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(125), 3, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "1", -3, "1e3"
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(-7), 2, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "-28", 0, "-28"
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(8), -3, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "1", 0
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(16), -2, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "4", 0
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(0), INT64_MIN, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 0
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(0), INT64_MAX, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 0
        );
    }    
    SECTION("Rounding tests (HALF_EVEN)")
    {
        jsoncons::bigdec value;
        std::error_code ec;

        // 1.25 -> 1.2 (tie, even)
        cbor::from_cbor_bigfloat(jsoncons::bigint(5), -2, value, 1, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "12", 1
        );

        // 1.75 -> 1.8 (tie, odd rounds up)
        cbor::from_cbor_bigfloat(jsoncons::bigint(7), -2, value, 1, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "18", 1
        );

        // -1.25 -> -1.2
        cbor::from_cbor_bigfloat(jsoncons::bigint(-5), -2, value, 1, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "-12", 1
        );

        // -1.75 -> -1.8
        cbor::from_cbor_bigfloat(jsoncons::bigint(-7), -2, value, 1, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "-18", 1
        );

        // 0.5 -> 0 (tie, even)
        cbor::from_cbor_bigfloat(jsoncons::bigint(1), -1, value, 0, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 0
        );

        // 1.5 -> 2 (tie, odd rounds up)
        cbor::from_cbor_bigfloat(jsoncons::bigint(3), -1, value, 0, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "2", 0
        );

        // 2.5 -> 2 (tie, even)
        cbor::from_cbor_bigfloat(jsoncons::bigint(5), -1, value, 0, ec);
        REQUIRE(!ec);
        expect_bigdec(value,
            "2", 0
        );

        // 3.5 -> 4 (tie, odd rounds up)
        cbor::from_cbor_bigfloat(jsoncons::bigint(7), -1, value, 0, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "4", 0
        );

        // -0.5 -> 0
        cbor::from_cbor_bigfloat(jsoncons::bigint(-1), -1, value, 0, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 0
        );

        // -1.5 -> -2
        cbor::from_cbor_bigfloat(jsoncons::bigint(-3), -1, value, 0, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "-2", 0
        );
    }
    SECTION("Very small values and exponent boundaries")
    {
        jsoncons::bigdec value;
        std::error_code ec;

        constexpr int64_t MIN = INT64_MIN;
        constexpr int64_t MAX = INT64_MAX;

        // Must round to zero quickly, without computing 5^(2^63).
        cbor::from_cbor_bigfloat(jsoncons::bigint(MIN), MIN, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 34
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(1), MIN, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 34
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(-1), MIN, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 34
        );

        // Zero must short-circuit even for extreme exponents.
        cbor::from_cbor_bigfloat(jsoncons::bigint(0), MIN, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 0
        );

        cbor::from_cbor_bigfloat(jsoncons::bigint(0), MAX, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 0
        );
        cbor::from_cbor_bigfloat(jsoncons::bigint(1), MIN, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "0", 34
        );
    }
    SECTION("Limb-boundary tests")
    {
        jsoncons::bigdec value;
        std::error_code ec;

        // 2^64 * 2^-64 = 1
        cbor::from_cbor_bigfloat(jsoncons::powb(jsoncons::bigint(2), 64), -64, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "1", 0
        );

        // 2^128 * 2^-128 = 1
        cbor::from_cbor_bigfloat(jsoncons::powb(jsoncons::bigint(2), 128), -128, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "1", 0
        );

        // -(2^128) * 2^-127 = -2
        cbor::from_cbor_bigfloat(-jsoncons::powb(jsoncons::bigint(2), 128), -127, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "-2", 0
        );

        // (2^64 + 1) * 2^-1
        // = 9223372036854775808.5
        cbor::from_cbor_bigfloat(jsoncons::powb(jsoncons::bigint(2), 64) + jsoncons::bigint(1), -1, value, 34, ec);
        REQUIRE(!ec);
        expect_bigdec(
            value,
            "92233720368547758085", 1
        );
    }
}

