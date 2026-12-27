// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h"
#endif

#include <jsoncons_ext/cbor/cbor.hpp>
#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>
#include <jsoncons/json.hpp>

#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <limits>
#include <catch/catch.hpp>

namespace cbor = jsoncons::cbor;
namespace jsonpointer = jsoncons::jsonpointer;

namespace 
{
    class MyIterator
    {
        const uint8_t* p_;
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = uint8_t;
        using difference_type = std::ptrdiff_t;
        using pointer = const uint8_t*; 
        using reference = const uint8_t&;

        MyIterator(const uint8_t* p)
            : p_(p)
        {
        }

        reference operator*() const
        {
            return *p_;
        }

        pointer operator->() const 
        {
            return p_;
        }

        MyIterator& operator++()
        {
            ++p_;
            return *this;
        }

        MyIterator operator++(int) 
        {
            MyIterator temp(*this);
            ++*this;
            return temp;
        }

        bool operator!=(const MyIterator& rhs) const
        {
            return p_ != rhs.p_;
        }
    };

} // namespace

TEST_CASE("cbor_ondemand_test")
{
    jsoncons::ojson j1 = jsoncons::ojson::parse(R"(
    {
       "application": "hiking",
       "reputons": [
       {
           "rater": "HikingAsylum",
           "assertion": "advanced",
           "rated": "Marilyn C",
           "rating": 0.90
         }
       ]
    }
    )");
 
    std::vector<uint8_t> c;
    cbor::encode_cbor(j1, c);

    auto v = cbor::decode_cbor<jsoncons::json>(c); 
    CHECK(v.is_object());
    CHECK_FALSE(v.is_array());

    const jsoncons::json& reputons = v.at("reputons");
    CHECK(reputons.is_array());

    const jsoncons::json& reputons_0 = reputons.at(0);

    const jsoncons::json& reputons_0_rated = reputons_0.at("rated");
    (void)reputons_0_rated;

    const jsoncons::json& rating = reputons_0.at("rating");
    CHECK(rating.as_double() == 0.90);

    for (const auto& member : v.object_range())
    {
        const auto& key = member.key();
        const jsoncons::json& jval = member.value();

        (void)key;
        (void)jval;

        //std::cout << key << ": " << jval << '\n';
    }
    //std::cout << '\n';

    for (const auto& element : reputons.array_range())
    {
        jsoncons::json j = element;
        //std::cout << j << '\n';
    }
    //std::cout << '\n';
}

TEST_CASE("jsonpointer_test")
{
    jsoncons::json j = jsoncons::json::parse(R"(
    {
       "application": "hiking",
       "reputons": [
       {
           "rater": "HikingAsylum",
           "assertion": "advanced",
           "rated": "Marilyn C",
           "rating": 0.90
         }
       ]
    }
    )");

    std::vector<uint8_t> v;
    cbor::encode_cbor(j, v);

    auto jdoc = cbor::decode_cbor<jsoncons::json>(v);
    std::string s;
    jdoc.dump(s);
    jsoncons::json j1 = jsoncons::json::parse(s);
    CHECK(j1 == j);

    std::error_code ec;
    const jsoncons::json& application = jsonpointer::get(jdoc, "/application", ec);
    CHECK_FALSE(ec);

    CHECK(application == j["application"]);

    const jsoncons::json& reputons_0_rated = jsonpointer::get(jdoc, "/reputons", ec);
    CHECK_FALSE(ec);

    jsoncons::json j4 = j["reputons"];
    CHECK(reputons_0_rated == j4);

    //std::cout << pretty_print(j3) << '\n';
}

TEST_CASE("as_string_test")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_array(10);
    encoder.bool_value(true);
    encoder.bool_value(false);
    encoder.null_value();
    encoder.string_value("Toronto");
    encoder.byte_string_value(jsoncons::byte_string{'H','e','l','l','o'});
    encoder.int64_value(-100);
    encoder.uint64_value(100);
    encoder.string_value("18446744073709551616", jsoncons::semantic_tag::bigint);
    encoder.double_value(10.5);
    encoder.string_value("-18446744073709551617", jsoncons::semantic_tag::bigint);
    encoder.end_array();
    encoder.flush();

    auto j = cbor::decode_cbor<jsoncons::json>(v);

    std::string s0;
    j[0].dump(s0);
    CHECK(std::string("true") == s0);
    CHECK(std::string("true") == j[0].as_string());
    CHECK(true == j[0].as<bool>());
    CHECK(j[0].is<bool>());

    std::string s1;
    j[1].dump(s1);
    CHECK(std::string("false") == s1);
    CHECK(std::string("false") == j[1].as_string());
    CHECK(false == j[1].as<bool>());
    CHECK(j[1].is<bool>());

    std::string s2;
    j[2].dump(s2);
    CHECK(std::string("null") == s2);
    CHECK(std::string("null") == j[2].as_string());

    std::string s3;
    j[3].dump(s3);
    CHECK(std::string("\"Toronto\"") == s3);
    CHECK(std::string("Toronto") == j[3].as_string());
    CHECK(std::string("Toronto") ==j[3].as<std::string>());

    std::string s4;
    j[4].dump(s4);
    CHECK(std::string("\"SGVsbG8\"") == s4);
    CHECK(std::string("SGVsbG8") == j[4].as_string());
    CHECK(jsoncons::byte_string({'H','e','l','l','o'}) == j[4].as<jsoncons::byte_string>());

    std::string s5;
    j[5].dump(s5);
    CHECK(std::string("-100") ==s5);
    CHECK(std::string("-100") == j[5].as_string());
    CHECK(-100 ==j[5].as<int>());

    std::string s6;
    j[6].dump(s6);
    CHECK(std::string("100") == s6);
    CHECK(std::string("100") == j[6].as_string());

    std::string s7;
    j[7].dump(s7);
    CHECK(std::string("18446744073709551616") == s7);

    std::string s8;
    j[8].dump(s8);
    CHECK(std::string("10.5") == s8);
    CHECK(std::string("10.5") == j[8].as_string());

    std::string s9;
    j[9].dump(s9);
    CHECK(std::string("-18446744073709551617") == s9);

}

TEST_CASE("dump cbor to string test")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_array();
    std::vector<uint8_t> bytes = {0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    jsoncons::bigint n;
    jsoncons::bigint::from_sign_magnitude(false, bytes.data(), bytes.size(), n);
    n = -1 - n;
    std::string s = n.to_string();
    encoder.string_value(s, jsoncons::semantic_tag::bigint);
    encoder.end_array();
    encoder.flush();

    auto j = cbor::decode_cbor<jsoncons::json>(v);

    std::string s0;
    j.dump(s0);
    CHECK("[-18446744073709551617]" == s0);
    //std::cout << s0 << '\n';

    std::string s1;
    auto options1 = jsoncons::json_options{}
        .bignum_format(jsoncons::bignum_format_kind::raw);
    j.dump(s1,options1);
    CHECK("[-18446744073709551617]" == s1);
    //std::cout << s1 << '\n';

    std::string s2;
    auto options2 = jsoncons::json_options{}
        .bignum_format(jsoncons::bignum_format_kind::base10);
    j.dump(s2,options2);
    CHECK("[\"-18446744073709551617\"]" == s2);
    //std::cout << s2 << '\n';

    std::string s3;
    auto options3 = jsoncons::json_options{}
        .bignum_format(jsoncons::bignum_format_kind::base64url);
    j.dump(s3,options3);
    CHECK("[\"~AQAAAAAAAAAA\"]" == s3);
    //std::cout << s3 << '\n';
} 

TEST_CASE("test_dump_to_stream")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_array();
    std::vector<uint8_t> bytes = {0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    jsoncons::bigint n;
    jsoncons::bigint::from_sign_magnitude(false, bytes.data(), bytes.size(), n);
    n = -1 - n;
    std::string s = n.to_string();
    encoder.string_value(s, jsoncons::semantic_tag::bigint);
    encoder.end_array();
    encoder.flush();

    auto j = cbor::decode_cbor<jsoncons::json>(v);

    std::ostringstream os0;
    j.dump(os0);
    CHECK("[-18446744073709551617]" == os0.str());
    //std::cout << os0.str() << '\n';

    std::ostringstream os1;
    auto options1 = jsoncons::json_options{}
        .bignum_format(jsoncons::bignum_format_kind::raw);
    j.dump(os1,options1);
    CHECK("[-18446744073709551617]" == os1.str());
    //std::cout << os1.str() << '\n';

    std::ostringstream os2;
    auto options2 = jsoncons::json_options{}
        .bignum_format(jsoncons::bignum_format_kind::base10);
    j.dump(os2,options2);
    CHECK("[\"-18446744073709551617\"]" == os2.str());
    //std::cout << os2.str() << '\n';

    std::ostringstream os3;
    auto options3 = jsoncons::json_options{}
        .bignum_format(jsoncons::bignum_format_kind::base64url);
    j.dump(os3,options3);
    CHECK("[\"~AQAAAAAAAAAA\"]" == os3.str());
    //std::cout << os3.str() << '\n';
} 

TEST_CASE("test_indefinite_length_object_iterator")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_object(); // indefinite length object
    encoder.key("City");
    encoder.string_value("Toronto");
    encoder.key("Province");
    encoder.string_value("Ontario");
    encoder.end_object(); 
    encoder.flush();
    auto bv2 = cbor::decode_cbor<jsoncons::json>(v);

    auto it2 = bv2.object_range().begin();
    CHECK_FALSE((it2 == bv2.object_range().end()));
    CHECK_FALSE((++it2 == bv2.object_range().end()));
    CHECK((++it2 == bv2.object_range().end()));
}

TEST_CASE("test_indefinite_length_array_iterator")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_array(); // indefinite length array
    encoder.string_value("Toronto");
    encoder.string_value("Ontario");
    encoder.end_array(); 
    encoder.flush();
    auto j = cbor::decode_cbor<jsoncons::json>(v);

    CHECK(2 == j.size());

    auto it2 = j.array_range().begin();
    CHECK_FALSE((it2 == j.array_range().end()));
    CHECK_FALSE((++it2 == j.array_range().end()));
    CHECK((++it2 == j.array_range().end()));

}

TEST_CASE("cbor array comparison test")
{
    std::vector<uint8_t> v1;
    cbor::cbor_bytes_encoder encoder1(v1);
    encoder1.begin_array(); // indefinite length array
    encoder1.string_value("Toronto");
    encoder1.string_value("Vancouver");
    encoder1.end_array(); 
    encoder1.flush();
    jsoncons::json j1 = cbor::decode_cbor<jsoncons::json>(v1);

    std::vector<uint8_t> v2;
    cbor::cbor_bytes_encoder serializer2(v2);
    serializer2.begin_array(); // indefinite length array
    serializer2.string_value("Toronto");
    serializer2.string_value("Vancouver");
    serializer2.end_array(); 
    serializer2.flush();
    jsoncons::json j2 = cbor::decode_cbor<jsoncons::json>(v2);

    std::vector<uint8_t> v3;
    cbor::cbor_bytes_encoder serializer3(v3);
    serializer3.begin_array(); // indefinite length array
    serializer3.string_value("Toronto");
    serializer3.string_value("Montreal");
    serializer3.end_array(); 
    serializer3.flush();
    jsoncons::json j3 = cbor::decode_cbor<jsoncons::json>(v3);

    SECTION("operator== test")
    {
        CHECK(j2 == j1);
        REQUIRE(2 == j1.size());
        REQUIRE(2 == j2.size());
        CHECK(j1[0] == j2[0]);
        CHECK(j1[1] == j2[1]);
    }

    SECTION("element operator== test")
    {
        CHECK_FALSE(j1 == j3);
        REQUIRE(2 == j1.size());
        REQUIRE(j1.size() == j3.size());
        CHECK(j1[0] == j3[0]);
        CHECK_FALSE(j1[1] == j3[1]);
    }
}

TEST_CASE("cbor object comparison")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder1(v);
    encoder1.begin_object(); // indefinite length array
    encoder1.key("City");
    encoder1.string_value("Montreal");
    encoder1.key("Amount");
    encoder1.string_value("273.15", jsoncons::semantic_tag::bigdec);
    encoder1.key("Date");
    encoder1.string_value("2018-05-07 12:41:07-07:00", jsoncons::semantic_tag::datetime) ;
    encoder1.end_object(); 
    encoder1.flush();
    jsoncons::json j1 = cbor::decode_cbor<jsoncons::json>(v);

    //std::cout << pretty_print(j1) << "\n";
 
    REQUIRE(3 == j1.size());

    std::vector<uint8_t> buf2;
    cbor::cbor_bytes_encoder serializer2(buf2);
    serializer2.begin_object(); // indefinite length array
    serializer2.key("City");
    serializer2.string_value("Toronto");
    serializer2.key("Amount");
    serializer2.string_value("273.15", jsoncons::semantic_tag::bigdec);
    serializer2.key("Date");
    serializer2.string_value("2018-10-18 12:41:07-07:00", jsoncons::semantic_tag::datetime) ;
    serializer2.end_object(); 
    serializer2.flush();
    jsoncons::json j2 = cbor::decode_cbor<jsoncons::json>(buf2);
    REQUIRE(j2.size() == j1.size());

    std::vector<uint8_t> buf3;
    cbor::cbor_bytes_encoder serializer3(buf3);
    serializer3.begin_object(); // indefinite length array
    serializer3.key("empty-object");
    serializer3.begin_object(0);
    serializer3.end_object();
    serializer3.key("empty-array");
    serializer3.begin_array(0);
    serializer3.end_array();
    serializer3.key("empty-string");
    serializer3.string_value("");
    serializer3.key("empty-byte_string");
    serializer3.byte_string_value(jsoncons::byte_string{});
    serializer3.end_object(); 
    serializer3.flush();
    jsoncons::json j3 = cbor::decode_cbor<jsoncons::json>(buf3);

    SECTION("contains")
    {
        CHECK(j1.contains("City"));
        CHECK(j1.contains("Amount"));
        CHECK(j1.contains("Date"));
        CHECK_FALSE(j1.contains("Country"));
    }

    SECTION("empty")
    {
        CHECK_FALSE(j3.empty());
        CHECK(j3["empty-object"].empty());
        CHECK(j3["empty-array"].empty());
        CHECK(j3["empty-string"].empty());
        CHECK(j3["empty-byte_string"].empty());
    }

    SECTION("size")
    {
        CHECK(3 == j1.size());
    }

    SECTION("operator==")
    {
        CHECK_FALSE(j1 == j2);
        CHECK_FALSE(j1["City"] == j2["City"]);
        CHECK(j1["Amount"] == j2["Amount"]);
        CHECK_FALSE(j1["Date"] == j2["Date"]);
    }
}

TEST_CASE("cbor member tests")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_object(); // indefinite length object
    encoder.key("empty-object");
    encoder.begin_object(0);
    encoder.end_object();
    encoder.key("empty-array");
    encoder.begin_array(0);
    encoder.end_array();
    encoder.key("empty-string");
    encoder.string_value("");
    encoder.key("empty-byte_string");
    encoder.byte_string_value(jsoncons::byte_string{});

    encoder.key("City");
    encoder.string_value("Montreal");
    encoder.key("Amount");
    encoder.string_value("273.15", jsoncons::semantic_tag::bigdec);
    encoder.key("Date");
    encoder.string_value("2018-05-07 12:41:07-07:00", jsoncons::semantic_tag::datetime) ;

    encoder.end_object(); 
    encoder.flush();
    auto j = cbor::decode_cbor<jsoncons::json>(v);

    SECTION("contains")
    {
        CHECK(j.contains("City"));
        CHECK(j.contains("Amount"));
        CHECK(j.contains("Date"));
        CHECK_FALSE(j.contains("Country"));
    }

    SECTION("empty")
    {
        CHECK_FALSE(j.empty());
        CHECK(j["empty-object"].empty());
        CHECK(j["empty-array"].empty());
        CHECK(j["empty-string"].empty());
        CHECK(j["empty-byte_string"].empty());
    }

    SECTION("size")
    {
        CHECK(7 == j.size());
    }
}

TEST_CASE("cbor conversion tests")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_array(); // indefinite length outer array
    encoder.begin_array(4); // a fixed length array
    encoder.string_value("foo");
    encoder.byte_string_value(std::vector<uint8_t>{'P','u','s','s'}); // no suggested conversion
    encoder.string_value("-18446744073709551617", jsoncons::semantic_tag::bigint);
    encoder.string_value("273.15", jsoncons::semantic_tag::bigdec);
    encoder.end_array();
    encoder.end_array();
    encoder.flush();

    auto j = cbor::decode_cbor<jsoncons::json>(v);
    REQUIRE(1 == j.size());

    auto range1 = j.array_range();
    auto it = range1.begin();
    const jsoncons::json& inner_array = *it++;
    REQUIRE(4 == inner_array.size());
    REQUIRE((it == range1.end()));

    auto range2 = inner_array.array_range();
    auto it2 = range2.begin();
    CHECK(it2->as_string() == "foo");
    it2++;
    CHECK(it2->as<std::vector<uint8_t>>() == std::vector<uint8_t>{'P','u','s','s'});
    it2++;
    CHECK(bool(it2->as<jsoncons::bigint>() == jsoncons::bigint("-18446744073709551617")));
    it2++;
    CHECK(bool(it2->as_string() == std::string{"273.15"}));
    it2++;
    CHECK((it2 == range2.end()));
}

TEST_CASE("cbor array as<> test")
{
    std::vector<uint8_t> v;
    cbor::cbor_bytes_encoder encoder(v);
    encoder.begin_array(); // indefinite length outer array
    encoder.string_value("foo");
    encoder.byte_string_value(jsoncons::byte_string({'b','a','r'}));
    encoder.string_value("-18446744073709551617", jsoncons::semantic_tag::bigint);
    encoder.string_value("273.15", jsoncons::semantic_tag::bigdec);
    encoder.string_value("2015-05-07 12:41:07-07:00", jsoncons::semantic_tag::datetime) ;
    encoder.int64_value(1431027667, jsoncons::semantic_tag::epoch_second);
    encoder.int64_value(-1431027667, jsoncons::semantic_tag::epoch_second);
    encoder.double_value(1431027667.5, jsoncons::semantic_tag::epoch_second);
    encoder.end_array();
    encoder.flush();

/*
9f -- Start indefinite length array 
  63 -- String value of length 3 
    666f6f -- "foo"
  43 -- Byte string value of length 3
    626172 -- 'b''a''r'
  c3 -- Tag 3 (negative bignum)
    49 Byte string value of length 9
      010000000000000000 -- Bytes content
  c4  - Tag 4 (decimal fraction)
    82 -- Array of length 2
      21 -- -2
      19 6ab3 -- 27315
  c0 -- Tag 0 (date-time)
    78 19 -- Length (25)
      323031352d30352d30372031323a34313a30372d30373a3030 -- "2015-05-07 12:41:07-07:00"
  c1 -- Tag 1 (epoch time)
    1a -- uint32_t
      554bbfd3 -- 1431027667 
  c1
    3a
      554bbfd2
  c1
    fb
      41d552eff4e00000
  ff -- "break" 
*/

    //std::cout << "v: \n";
    //for (auto c : v)
    //{
    //    std::cout << std::hex << std::setprecision(2) << std::setw(2)
    //              << std::setfill('0') << static_cast<int>(c);
    //}
    //std::cout << "\n\n";

    auto j = cbor::decode_cbor<jsoncons::json>(v); // a non-owning view of the CBOR v

    CHECK(8 == j.size());

    SECTION("j[0].is<T>()")
    {
        CHECK(j[0].is<std::string>());
        CHECK(j[1].is<jsoncons::byte_string>());
        CHECK(j[1].is<jsoncons::byte_string_view>());
        CHECK(j[2].is<jsoncons::bigint>());
        CHECK(j[3].is_string());
        CHECK(j[3].tag() == jsoncons::semantic_tag::bigdec);
        CHECK(j[4].is<std::string>());
        CHECK(j[5].is<int>());
        CHECK(j[5].is<unsigned int>());
        CHECK(j[6].is<int>());
        CHECK_FALSE(j[6].is<unsigned int>());
        CHECK(j[7].is<double>());
    }

    SECTION("j[0].as<T>()")
    {
        CHECK(j[0].as<std::string>() == std::string("foo"));
        CHECK(j[1].as<jsoncons::byte_string>() == jsoncons::byte_string({'b','a','r'}));
        CHECK(j[2].as<std::string>() == std::string("-18446744073709551617"));
        CHECK(bool(j[2].as<jsoncons::bigint>() == jsoncons::bigint("-18446744073709551617")));
        CHECK(j[3].as<std::string>() == std::string("273.15"));
        CHECK(j[4].as<std::string>() == std::string("2015-05-07 12:41:07-07:00"));
        CHECK(j[5].as<int64_t>() == 1431027667);
        CHECK(j[5].as<uint64_t>() == 1431027667U);
        CHECK(j[6].as<int64_t>() == -1431027667);
        CHECK(j[7].as<double>() == 1431027667.5);
    }

    SECTION("array_iterator is<T> test")
    {
        auto it = j.array_range().begin();
        CHECK(it++->is<std::string>());
        CHECK(it++->is<jsoncons::byte_string>());
        CHECK(it++->is<jsoncons::bigint>());
        CHECK(it++->is<std::string>());
        CHECK(it++->is<std::string>());
        CHECK(it++->is<int>());
        CHECK(it++->is<int>());
        CHECK(it++->is<double>());
    }
}

TEST_CASE("cbor decode to bigfloat tests")
{
    SECTION("1.5")
    {
        std::vector<uint8_t> v = {0xc5, // Tag 5 
                                  0x82, // Array of length 2
                                  0x20, // -1 
                                  0x03 // 3 
                                 };

        auto j = cbor::decode_cbor<jsoncons::json>(v);

        //std::cout << j << "\n";

        double val = j.as<double>();
        CHECK(val == Approx(1.5).epsilon(0.0000000001));
    }
    SECTION("-1.5")
    {
        std::vector<uint8_t> v = {0xc5, // Tag 5
                                  0x82, // Array of length 2
                                  0x20, // -1
                                  0x22 // -3
                                 };

        auto j = cbor::decode_cbor<jsoncons::json>(v);
        //std::string s = j.as<std::string>();
        //CHECK(s == std::string("-1.5"));

        double val = j.as<double>();
        CHECK(val == Approx(-1.5).epsilon(0.0000000001));
    }
    SECTION("most negative mantissa and exponent")
    {
        std::vector<uint8_t> v = {0xc5, // Tag 5
                                  0x82, // Array of length 2
                                  0x3b,0x7f,0xff,0xff,0xff,0xff,0xff,0xff,0xff, // -9223372036854775808
                                  0x3b,0x7f,0xff,0xff,0xff,0xff,0xff,0xff,0xff // -9223372036854775808
                                 };

        auto result = cbor::try_decode_cbor<jsoncons::json>(v);
        REQUIRE(result); // bigdec scale overflow
        CHECK("0e-34" == (*result).to_string());
        
    }
}

TEST_CASE("encode decode cbor source")
{
    std::vector<uint8_t> input = {
0x88, // Array of length 8
  0x63, // String value of length 3 
    0x66,0x6f,0x6f, // "foo"
  0x43, // Byte string value of length 3
    0x62,0x61,0x72, // 'b''a''r'
  0xc3, // Tag 3 (negative bignum)
    0x49, // Byte string value of length 9
      0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // Bytes content
  0xc4, //Tag 4 (decimal fraction)
    0x82, // Array of length 2
      0x21, // -2
      0x19,0x6a,0xb3, // 27315
  0xc0, // Tag 0 (date-time)
    0x78,0x19, // Length (25)
      0x32,0x30,0x31,0x35,0x2d,0x30,0x35,0x2d,0x30,0x37,0x20,0x31,0x32,0x3a,0x34,0x31,0x3a,0x30,0x37,0x2d,0x30,0x37,0x3a,0x30,0x30, // "2015-05-07 12:41:07-07:00"
  0xc1, // Tag 1 (epoch time)
    0x1a, // uint32_t
      0x55,0x4b,0xbf,0xd3, // 1431027667 
  0xc1,
    0x3a,
      0x55,0x4b,0xbf,0xd2,
  0xc1,
    0xfb,
      0x41,0xd5,0x52,0xef,0xf4,0xe0,0x00,0x00
};

    SECTION("from bytes")
    {
        jsoncons::ojson j = cbor::decode_cbor<jsoncons::ojson>(input);

        std::vector<uint8_t> buffer;
        cbor::encode_cbor(j, buffer);
        CHECK(buffer == input);
    }

    SECTION("from stream")
    {
        std::string s(reinterpret_cast<const char*>(input.data()), input.size());
        std::stringstream is(std::move(s));

        jsoncons::ojson j = cbor::decode_cbor<jsoncons::ojson>(is);

        std::vector<uint8_t> buffer;
        cbor::encode_cbor(j, buffer);
        CHECK(buffer == input);
    }

    SECTION("from iterator source")
    {
        jsoncons::ojson j = cbor::decode_cbor<jsoncons::ojson>(input.begin(), input.end());

        std::vector<uint8_t> buffer;
        cbor::encode_cbor(j, buffer);
        CHECK(buffer == input);
    }

    SECTION("from custom iterator source")
    {
        MyIterator it(input.data());
        MyIterator end(input.data() + input.size());

        jsoncons::ojson j = cbor::decode_cbor<jsoncons::ojson>(it, end);

        std::vector<uint8_t> buffer;
        cbor::encode_cbor(j, buffer);
        CHECK(buffer == input);
    }
}

TEST_CASE("decode_cbor map with non-string keys")
{
    SECTION("uint key")
    {
        std::vector<uint8_t> data = {
            0x82,                               // Array(2)
            0xA2,                               // Map (2)
            0x01,                               // Key 1
            0x63, 0x6F, 0x6E, 0x65,             // Text "one"
            0x02,                               // Key 2
            0x63, 0x74, 0x77, 0x6F,             // Text "two"
            0xA2,                               // Map(2)
            0x0A,                               // Key 10
            0x67, 0x68, 0x75, 0x6E,             
            0x64, 0x72, 0x65, 0x64,             // Value "hundred"
            0x14,                               // Key 20
            0x6B, 0x74, 0x77, 0x6F, 0x20, 0x68, 
            0x75, 0x6E, 0x64, 0x72, 0x65, 0x64  // Value "two hundred" 
        };

        auto v = cbor::decode_cbor<std::vector<std::map<uint64_t, std::string>>>(data);
        REQUIRE(2 == v.size());
        REQUIRE(2 == v[0].size());
        CHECK("one" == v[0].at(1));
        CHECK("two" == v[0].at(2));
        REQUIRE(2 == v[1].size());
        CHECK("hundred" == v[1].at(10));
        CHECK("two hundred" == v[1].at(20));
    }
}

TEST_CASE("cbor nested semantic tags with differing argument widths")
{
    SECTION("tag 100 wrapping tag 1 wrapping 0")
    {
        std::vector<uint8_t> v = {0xD8,0x64,0xC1,0x00}; // tag 100 (tag 1 (0))
        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        CHECK(j.as<uint64_t>() == 0);
    }
    SECTION("tag 1 wrapping tag 100 wrapping 0")
    {
        std::vector<uint8_t> v = {0xC1,0xD8,0x64,0x00}; // tag 1 (tag 100 (0))
        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        CHECK(j.as<uint64_t>() == 0);
    }
    SECTION("tag 24 wrapping tag 1 wrapping 0")
    {
        std::vector<uint8_t> v = {0xD8,0x18,0xC1,0x00}; // tag 24 (tag 1 (0))
        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        CHECK(j.as<uint64_t>() == 0);
    }
    SECTION("tag 500 wrapping tag 1 wrapping 0")
    {
        std::vector<uint8_t> v = {0xD9,0x01,0xF4,0xC1,0x00}; // tag 500 (tag 1 (0))
        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        CHECK(j.as<uint64_t>() == 0);
    }
    SECTION("tag 70000 wrapping tag 1 wrapping 0")
    {
        std::vector<uint8_t> v = {0xDA,0x00,0x01,0x11,0x70,0xC1,0x00}; // tag 70000 (tag 1 (0))
        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        CHECK(j.as<uint64_t>() == 0);
    }
    SECTION("same-width nested tags")
    {
        std::vector<uint8_t> v = {0xC1,0xC2,0x00}; // tag 1 (tag 2 (0))
        auto j = cbor::decode_cbor<jsoncons::ojson>(v);
        CHECK(j.as<uint64_t>() == 0);
        // The inner tag 2 must not be misread as tag 1 (epoch_second).
        CHECK(j.tag() == jsoncons::semantic_tag::none);
    }
    SECTION("nested tag with reserved additional information is rejected")
    {
        std::vector<uint8_t> v = {0xC1,0xDC,0x00}; // tag 1 (tag with reserved additional information 0x1C)
        auto result = cbor::try_decode_cbor<jsoncons::ojson>(v);
        REQUIRE_FALSE(result);
        CHECK(result.error().code() == cbor::cbor_errc::reserved_additional_info);
    }
}


TEST_CASE("decode_cbor empty strings")
{
    SECTION("empty byte string")
    {
        auto j = cbor::decode_cbor<jsoncons::json>(std::vector<uint8_t>{0x40});
        REQUIRE(j.is_byte_string());
        CHECK(j.as<std::vector<uint8_t>>().empty());
    }
    SECTION("empty text string")
    {
        auto j = cbor::decode_cbor<jsoncons::json>(std::vector<uint8_t>{0x60});
        CHECK(j.as<std::string>().empty());
    }
}

TEST_CASE("cbor half precision values as integers")
{
    // [1.0, 5.5, -2.0]
    std::vector<uint8_t> input = {0x83,0xf9,0x3c,0x00,0xf9,0x45,0x80,0xf9,0xc0,0x00};
    std::vector<int> expected = {1,5,-2};

    SECTION("json as")
    {
        auto j = cbor::decode_cbor<jsoncons::json>(input);

        CHECK(j[0].as<int>() == 1);
        CHECK(j[0].as<uint64_t>() == 1);
        CHECK(j[1].as<int>() == 5);
        CHECK(j[2].as<int>() == -2);
        CHECK(j[0].as<uint16_t>() == 0x3c00); // the encoded value
        CHECK(j.as<std::vector<int>>() == expected);
    }
    SECTION("decode_cbor")
    {
        CHECK(cbor::decode_cbor<std::vector<int>>(input) == expected);
    }
    SECTION("cursor")
    {
        cbor::cbor_bytes_cursor cursor(input);
        cursor.next();
        CHECK(cursor.current().event_type() == jsoncons::staj_events::half_value);
        CHECK(cursor.current().get<int>() == 1);
        CHECK(cursor.current().get<uint16_t>() == 0x3c00); // the encoded value
    }
    SECTION("json values in a container")
    {
        auto v = cbor::decode_cbor<std::vector<jsoncons::json>>(input);
        REQUIRE(v.size() == 3);
        CHECK(v[0].as<double>() == 1.0);
        CHECK(v[1].as<double>() == 5.5);
        CHECK(v[2].as<double>() == -2.0);

        // {"x": 1.5}
        auto m = cbor::decode_cbor<std::map<std::string,jsoncons::json>>(std::vector<uint8_t>{0xa1,0x61,'x',0xf9,0x3e,0x00});
        CHECK(m["x"].as<double>() == 1.5);
    }
    SECTION("not representable")
    {
        // [Infinity, NaN, -2.0]
        std::vector<uint8_t> input2 = {0x83,0xf9,0x7c,0x00,0xf9,0x7e,0x00,0xf9,0xc0,0x00};
        auto j = cbor::decode_cbor<jsoncons::json>(input2);

        CHECK_THROWS(j[0].as<int>());
        CHECK_THROWS(j[1].as<int>());
        CHECK_THROWS(j[2].as<unsigned>());

        cbor::cbor_bytes_cursor cursor(input2);
        cursor.next();
        std::error_code ec;
        cursor.current().get<int>(ec);
        CHECK(ec == jsoncons::conv_errc::not_integer);
    }
}
