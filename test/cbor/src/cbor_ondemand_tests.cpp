// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h" // test no inadvertant macro expansions
#endif

#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <common/mock_stateful_allocator.hpp>

#include <algorithm>
#include <limits>
#include <string>
#include <utility>
#include <vector>
#include <catch/catch.hpp>
#if defined(__has_include)
#  if __has_include(<stdfloat>)
#    include <stdfloat>
#  endif
#endif

namespace cbor = jsoncons::cbor;

namespace {

jsoncons::expected<cbor::ondemand::cbor_item,cbor::ondemand::read_error> parse(const std::vector<uint8_t>& data)
{
    return cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data.data(), data.size()));
}

cbor::ondemand::cbor_item parse_item(const std::vector<uint8_t>& data)
{
    auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data.data(), data.size()));
    REQUIRE(result.has_value());
    return result.value();
}

cbor::cbor_errc parse_errc(const std::vector<uint8_t>& data)
{
    auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data.data(), data.size()));
    return result ? cbor::cbor_errc::success : result.error().code();
}

template <typename T, typename SizeType = uint8_t>
struct dummy_container
{
    using value_type = T;
    using size_type = SizeType;

    void clear() noexcept
    {
    }

    void push_back(value_type)
    {
    }

    void reserve(size_type)
    {
    }

    size_type size() const noexcept
    {
        return 0;
    }
};

} // namespace

TEST_CASE("cbor ondemand read and read_item")
{
    SECTION("read returns the first item and the tail")
    {
        std::vector<uint8_t> data = {0x01,0x02};
        auto result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());
        CHECK(result.value().head.encoded_bytes().data() == data.data());
        CHECK(result.value().head.encoded_bytes().size() == 1);
        CHECK(result.value().tail.data() == data.data() + 1);
        CHECK(result.value().tail.size() == 1);
    }

    SECTION("read walks a sequence of items")
    {
        std::vector<uint8_t> data = {0x01,0x61,'a',0x80};
        jsoncons::span<const uint8_t> rest(data.data(), data.size());
        std::size_t count = 0;
        while (!rest.empty())
        {
            auto result = cbor::ondemand::read_sequence(rest);
            REQUIRE(result.has_value());
            rest = result.value().tail;
            ++count;
        } 
        CHECK(count == 3);
    }

    SECTION("read_item rejects trailing bytes with their position")
    {
        std::vector<uint8_t> data = {0x01,0x02};
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::trailing_data);
        CHECK(result.error().position() == 1);

        std::vector<uint8_t> exact = {0x01};
        CHECK(cbor::ondemand::read_item(jsoncons::span<const uint8_t>(exact)).has_value());
    }

    SECTION("empty input fails at position zero")
    {
        auto result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>());
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::unexpected_eof);
        CHECK(result.error().position() == 0);
    }

    SECTION("errors carry the position where reading stopped")
    {
        // [1, <invalid head 0x1f>]
        std::vector<uint8_t> data = {0x82,0x01,0x1f};
        auto result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(data));
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::unknown_type);
        CHECK(result.error().position() == 3);
    }
}

TEST_CASE("cbor ondemand reading validates well-formedness")
{
    SECTION("nesting at the default depth bound succeeds")
    {
        std::vector<uint8_t> data(cbor::ondemand::read_options::default_max_nesting_depth, 0x81);
        data.push_back(0x01);
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());
        CHECK(result.value().encoded_bytes().size() == data.size());
    }

    SECTION("nesting past the depth bound is rejected")
    {
        std::vector<uint8_t> data(cbor::ondemand::read_options::default_max_nesting_depth + 1, 0x81);
        data.push_back(0x01);
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::max_nesting_depth_exceeded);

        CHECK(cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data), 
            cbor::ondemand::read_options{}.max_nesting_depth(4000)).has_value());
    }

    SECTION("tag chains do not consume nesting depth or stack")
    {
        std::vector<uint8_t> data(1000000, 0xc0);
        data.push_back(0x01);
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());

        std::size_t count = 0;
        for (uint64_t tag : result.value().tags())
        {
            CHECK(tag == 0);
            ++count;
        }
        CHECK(count == 1000000);
    }

    SECTION("containers claiming huge counts are rejected")
    {
        std::vector<uint8_t> array = {0x9a,0xff,0xff,0xff,0xff};
        auto array_result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(array));
        REQUIRE_FALSE(array_result.has_value());
        CHECK(array_result.error().code() == cbor::cbor_errc::unexpected_eof);

        std::vector<uint8_t> map = {0xba,0xff,0xff,0xff,0xff};
        auto map_result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(map));
        REQUIRE_FALSE(map_result.has_value());
        CHECK(map_result.error().code() == cbor::cbor_errc::unexpected_eof);
    }

    SECTION("a count beyond the input fails at its first malformed item, else EOF")
    {
        CHECK(parse_errc({0x91,0xff}) == cbor::cbor_errc::unknown_type);
        CHECK(parse_errc({0xb1,0x01,0xff}) == cbor::cbor_errc::unknown_type);
        CHECK(parse_errc({0x9b,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0xff}) == cbor::cbor_errc::unknown_type);
        CHECK(parse_errc({0x91,0x01}) == cbor::cbor_errc::unexpected_eof);
    }

    SECTION("definite and indefinite nesting can mix")
    {
        // [_ {1: [2]}, [], {} ] followed by trailing bytes
        std::vector<uint8_t> data = {0x9f,0xa1,0x01,0x81,0x02,0x80,0xa0,0xff,0x63,'a','b','c'};
        auto result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());
        CHECK(result.value().head.encoded_bytes().size() == 8);
        CHECK(result.value().tail.size() == 4);
    }

    SECTION("an indefinite map break may not split a key from its value")
    {
        std::vector<uint8_t> dangling_key = {0xbf,0x01,0xff};
        auto result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(dangling_key));
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::unknown_type);

        std::vector<uint8_t> complete_entry = {0xbf,0x01,0x02,0xff};
        CHECK(cbor::ondemand::read_item(jsoncons::span<const uint8_t>(complete_entry)).has_value());
    }

    SECTION("a tag chain that runs to the end of the input is rejected")
    {
        CHECK(parse_errc({0xc0}) == cbor::cbor_errc::unexpected_eof);
        CHECK(parse_errc({0xc0,0xc1}) == cbor::cbor_errc::unexpected_eof);
        CHECK(parse_errc({0xd8,0x20}) == cbor::cbor_errc::unexpected_eof);
        CHECK(parse_errc({0x81,0xc0}) == cbor::cbor_errc::unexpected_eof);
    }

    SECTION("an invalid indefinite integer is rejected")
    {
        std::vector<uint8_t> data = {0x1f};
        auto result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(data));
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::unknown_type);
    }

    SECTION("a two-byte simple value below 32 is not well-formed")
    {
        // RFC 8949 3.3
        std::vector<uint8_t> below = {0xf8,0x13};
        auto below_result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(below));
        REQUIRE_FALSE(below_result.has_value());
        CHECK(below_result.error().code() == cbor::cbor_errc::unknown_type);

        std::vector<uint8_t> nested = {0x81,0xf8,0x00};
        CHECK_FALSE(cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(nested)).has_value());

        std::vector<uint8_t> at_32 = {0xf8,0x20};
        auto at_32_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(at_32));
        REQUIRE(at_32_result.has_value());
        CHECK(at_32_result.value().type() == cbor::ondemand::cbor_type::simple);
        CHECK(at_32_result.value().argument() == 32);
    }
}

TEST_CASE("cbor ondemand rejects the RFC 8949 compliance vectors")
{
    // The vectors of cbor_compliance_tests.cpp, through read_item.
    using cbor::cbor_errc;

    CHECK(parse_errc({0x18}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x19}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x19,0x00}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x1a}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x1a,0x00}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x1a,0x00,0x00}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x1a,0x00,0x00,0x00}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x1b,0x00,0x00,0x00}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x1c}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0x1d}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0x1e}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0xfc}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0xfd}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0xfe}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0x44,01,02,03}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x5f}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0x5f,0x01,0xff}) == cbor_errc::illegal_chunked_string);
    CHECK(parse_errc({0x64,0x49,0x45,0x54}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x74,0x32,0x30,0x31,0x33}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x7f,0x01,0xff}) == cbor_errc::illegal_chunked_string);
    CHECK(parse_errc({0x7f,0x65,0x73,0x74,0x72,0x65,0x61,0x64,0x6d,0x69,0x6e}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0x62,0xc0,0xae}) == cbor::cbor_errc::invalid_utf8);   // invalid utf8
    CHECK(parse_errc({0x81}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0x82,0x01}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0x81,0x81,0x81,0x81,0x81}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc(std::vector<uint8_t>(160, 0x81)) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0x81,0xfe}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0x9f}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0x9f,0x01}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0x9f,0xfe,0xff}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0x91,0xff}) == cbor_errc::unknown_type);
    CHECK(parse_errc({0xa1}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0xa1,0xfe,0x01}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0xa1,0x61,0x61}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0xa1,0x61,0x61,0xfe}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0xa2,0x01,0x02}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0xbf}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0xbf,0x00,0x01,0x03,0xff}) == cbor_errc::unknown_type);
    CHECK(parse_errc({0xbf,0x61,0x61}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0xbf,0x61,0x61,0x01}) == cbor_errc::unexpected_eof);
    CHECK(parse_errc({0xbf,0xfe,0x01}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0xbf,0x01,0xfe}) == cbor_errc::reserved_additional_info);
    CHECK(parse_errc({0xa1,0xff}) == cbor_errc::unknown_type);
    CHECK(parse_errc({0xa1,0x00,0xff}) == cbor_errc::unknown_type);
    CHECK(parse_errc({0xff}) == cbor_errc::unknown_type);
    CHECK(parse_errc({0x18}) == cbor_errc::length_too_large);
    CHECK(parse_errc({0xff}) == cbor_errc::unknown_type);
}

TEST_CASE("cbor ondemand item exposes wire structure")
{
    SECTION("kinds follow the untagged major type")
    {
        CHECK(parse_item({0x00}).major_type() == cbor::cbor_major_type::unsigned_integer);
        CHECK(parse_item({0x20}).major_type() == cbor::cbor_major_type::negative_integer);
        CHECK(parse_item({0x00}).type() == cbor::ondemand::cbor_type::unsigned_integer);
        CHECK(parse_item({0x20}).type() == cbor::ondemand::cbor_type::negative_integer);
        CHECK(parse_item({0x41,0x01}).type() == cbor::ondemand::cbor_type::byte_string);
        CHECK(parse_item({0x61,'a'}).type() == cbor::ondemand::cbor_type::text_string);
        CHECK(parse_item({0x80}).type() == cbor::ondemand::cbor_type::array);
        CHECK(parse_item({0xa0}).type() == cbor::ondemand::cbor_type::map);
        CHECK(parse_item({0xf4}).type() == cbor::ondemand::cbor_type::boolean);
    }

    SECTION("argument exposes the head argument")
    {
        CHECK(parse_item({0x0a}).argument() == 10);
        CHECK(parse_item({0x18,0x64}).argument() == 100);
        CHECK(parse_item({0x63,'a','b','c'}).argument() == 3);
        CHECK(parse_item({0x82,0x01,0x02}).argument() == 2);
        CHECK(parse_item({0xf6}).argument() == 22);   // null
        CHECK(parse_item({0xf7}).argument() == 23);   // undefined
    }

    SECTION("indefinite length is visible")
    {
        std::vector<uint8_t> data = {0x9f,0x01,0xff};
        cbor::ondemand::cbor_item scanned = parse_item(data);
        CHECK(scanned.indefinite());
        CHECK(scanned.argument() == 0);
        CHECK_FALSE(parse_item({0x81,0x01}).indefinite());
    }

    SECTION("tags are exposed, not interpreted")
    {
        std::vector<uint8_t> data = {0xd8,0x40,0xc2,0x42,0x01,0x02};   // tag 64, tag 2, bytes
        cbor::ondemand::cbor_item tagged = parse_item(data);
        CHECK(tagged.major_type() == cbor::cbor_major_type::byte_string);
        CHECK(tagged.type() == cbor::ondemand::cbor_type::bignum);

        std::vector<uint64_t> tags;
        for (uint64_t tag : tagged.tags())
        {
            tags.push_back(tag);
        }
        CHECK((tags == std::vector<uint64_t>{64,2}));

        std::vector<uint8_t> untagged = {0x01};
        CHECK(parse_item(untagged).tags().empty());
    }

    SECTION("encoded_bytes covers the whole item, tags included")
    {
        std::vector<uint8_t> data = {0xc1,0x0a};
        cbor::ondemand::cbor_item tagged = parse_item(data);
        CHECK(tagged.encoded_bytes().data() == data.data());
        CHECK(tagged.encoded_bytes().size() == data.size());
    }
}

TEST_CASE("cbor ondemand typed accessors")
{
    SECTION("uint64_value")
    {
        cbor::ondemand::access_result<uint64_t> r;
        CHECK((r = parse_item({0x00}).get_uint64()));
        CHECK(*r == 0);
        CHECK((r = parse_item({0x1b,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff}).get_uint64()));
        CHECK(*r == (std::numeric_limits<uint64_t>::max)());

        CHECK_FALSE(parse_item({0x20}).get_uint64());
        CHECK_FALSE(parse_item({0x61,'a'}).get_uint64());
    }

    SECTION("int64_value")
    {
        cbor::ondemand::access_result<int64_t> r;
        CHECK((r = parse_item({0x0a}).get_int64()));
        CHECK(*r == 10);
        CHECK((r = parse_item({0x20}).get_int64()));
        CHECK(*r == -1);
        CHECK((r = parse_item({0x1b,0x7f,0xff,0xff,0xff,0xff,0xff,0xff,0xff}).get_int64()));
        CHECK(*r == (std::numeric_limits<int64_t>::max)());
        CHECK((r = parse_item({0x3b,0x7f,0xff,0xff,0xff,0xff,0xff,0xff,0xff}).get_int64()));
        CHECK(*r == (std::numeric_limits<int64_t>::min)());

        CHECK_FALSE(parse_item({0x1b,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00}).get_int64());
        CHECK_FALSE(parse_item({0x3b,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00}).get_int64());
    }

    SECTION("bool_value")
    {
        cbor::ondemand::access_result<bool> r;
        CHECK((r = parse_item({0xf5}).get_bool()));
        CHECK(*r);
        CHECK((r = parse_item({0xf4}).get_bool()));
        CHECK_FALSE(*r);
        CHECK_FALSE(parse_item({0xf6}).get_bool());
    }

    SECTION("double_value")
    {
        cbor::ondemand::access_result<double> r;
        CHECK((r = parse_item({0xf9,0x3c,0x00}).get_double()));
        CHECK(*r == 1.0);
        CHECK((r = parse_item({0xf9,0x7c,0x00}).get_double()));
        CHECK(*r == std::numeric_limits<double>::infinity());
        CHECK((r = parse_item({0xfa,0x3f,0xc0,0x00,0x00}).get_double()));
        CHECK(*r == 1.5);
        CHECK((r = parse_item({0xfb,0x3f,0xf1,0x99,0x99,0x99,0x99,0x99,0x9a}).get_double()));
        CHECK(*r == 1.1);

        CHECK_FALSE(parse_item({0x01}).get_double());
    }

    SECTION("a tagged scalar still reads, with its tag visible")
    {
        std::vector<uint8_t> data = {0xc1,0x0a};   // tag 1 (epoch time) 10
        cbor::ondemand::cbor_item tagged = parse_item(data);
        CHECK_FALSE(tagged.tags().empty());
        cbor::ondemand::access_result<uint64_t> r;
        CHECK((r = tagged.get_uint64()));
        CHECK(*r == 10);
    }

    SECTION("text views definite jsoncons::string_view in place")
    {
        std::vector<uint8_t> data = {0x63,'a','b','c'};
        cbor::ondemand::cbor_item text_item = parse_item(data);
        cbor::ondemand::access_result<jsoncons::string_view> r;
        REQUIRE((r = text_item.get_string()));
        CHECK(std::string((*r).data(), (*r).size()) == "abc");
        CHECK(reinterpret_cast<const uint8_t*>((*r).data()) == data.data() + 1);

        std::vector<uint8_t> empty = {0x60};
        REQUIRE((r = parse_item(empty).get_string()));
        CHECK((*r).empty());

        std::vector<uint8_t> chunked = {0x7f,0x61,'a',0xff};
        CHECK_FALSE(parse_item(chunked).get_string());
        std::vector<uint8_t> bytes = {0x41,0x01};
        CHECK_FALSE(parse_item(bytes).get_string());

    }

    SECTION("text string definite with utf8 error")
    {
        std::vector<uint8_t> data = {
            0x63,             // CBOR text string, length 3
            0x61, 0xFF, 0x62  // 'a', invalid UTF-8 byte, 'b'
        };

        CHECK(parse_errc(data) == cbor::cbor_errc::invalid_utf8);   // invalid utf8

        /*cbor::ondemand::cbor_item text_item = parse_item(data);
        cbor::ondemand::access_result<jsoncons::string_view> r;
        REQUIRE_FALSE((r = text_item.get_string()));
        CHECK((r.error().code() == cbor::ondemand::access_errc::invalid_utf8));

        // utf-8 validation state is cached, check again 
        REQUIRE_FALSE((r = text_item.get_string()));
        CHECK((r.error().code() == cbor::ondemand::access_errc::invalid_utf8));*/
    }
    SECTION("text string indefinite with utf8 error")
    {
        std::vector<uint8_t> data =  {
            0x7F,             // Indefinite-length CBOR text string
            0x62, 0x61, 0xC3, // Chunk 1: 'a' + first byte of sequence
            0x62, 0xA9, 0x62, // Chunk 2: second byte of sequence + 'b'
            0xFF              // Break
        };

        CHECK(parse_errc(data) == cbor::cbor_errc::invalid_utf8);   // invalid utf8
        /*cbor::ondemand::cbor_item text_item = parse_item(data);
        cbor::ondemand::access_result<jsoncons::string_view> r;
        REQUIRE_FALSE((r = text_item.get_string()));
        CHECK((r.error().code() == cbor::ondemand::access_errc::non_contiguous));
        std::string buf;
        cbor::ondemand::access_result<void> r2;
        REQUIRE_FALSE((r2 = text_item.copy_string(buf)));
        CHECK((r2.error().code() == cbor::ondemand::access_errc::invalid_utf8));
        // utf-8 validation state is cached, check again
        REQUIRE_FALSE((r2 = text_item.copy_string(buf)));
        CHECK((r2.error().code() == cbor::ondemand::access_errc::invalid_utf8));*/
    }

#if defined(JSONCONS_HAS_CHAR8)
    SECTION("text views definite jsoncons::u8string_view in place")
    {
        std::vector<uint8_t> data = {0x63,'a','b','c'};
        cbor::ondemand::cbor_item text_item = parse_item(data);
        cbor::ondemand::access_result<jsoncons::u8string_view> r;
        REQUIRE((r = text_item.get_u8string()));
        CHECK(std::u8string((*r).data(), (*r).size()) == u8"abc");
        CHECK(reinterpret_cast<const uint8_t*>((*r).data()) == data.data() + 1);

        std::vector<uint8_t> empty = {0x60};
        REQUIRE((r = parse_item(empty).get_u8string()));
        CHECK((*r).empty());

        std::vector<uint8_t> chunked = {0x7f,0x61,'a',0xff};
        CHECK_FALSE(parse_item(chunked).get_u8string());
        std::vector<uint8_t> bytes = {0x41,0x01};
        CHECK_FALSE(parse_item(bytes).get_u8string());
    }
    SECTION("text views definite std::u8string_view in place")
    {
        std::vector<uint8_t> data = {0x63, 'a', 'b', 'c'};
        cbor::ondemand::cbor_item text_item = parse_item(data);
        cbor::ondemand::access_result<std::u8string_view> r;
        REQUIRE((r = text_item.get_u8string()));
        CHECK(std::u8string((*r).data(), (*r).size()) == u8"abc");
        CHECK(reinterpret_cast<const uint8_t*>((*r).data()) == data.data() + 1);

        std::vector<uint8_t> empty = {0x60};
        REQUIRE((r = parse_item(empty).get_u8string()));
        CHECK((*r).empty());

        std::vector<uint8_t> chunked = {0x7f, 0x61, 'a', 0xff};
        CHECK_FALSE(parse_item(chunked).get_u8string());
        std::vector<uint8_t> bytes = {0x41, 0x01};
        CHECK_FALSE(parse_item(bytes).get_u8string());
    }
#endif

    SECTION("bytes views definite strings in place")
    {
        std::vector<uint8_t> data = {0x43,0x01,0x02,0x03};
        cbor::ondemand::access_result<jsoncons::span<const uint8_t>> r;
        REQUIRE((r = parse_item(data).get_byte_string()));
        CHECK((*r).data() == data.data() + 1);
        CHECK((*r).size() == 3);
    }
}

TEST_CASE("cbor ondemand copying accessors are transactional")
{
    SECTION("text assembles chunked strings")
    {
        std::string s;
        REQUIRE(parse_item({0x63,'a','b','c'}).copy_string(s));
        CHECK(s == "abc");
        REQUIRE(parse_item({0x7f,0x62,'h','e',0x63,'l','l','o',0xff}).copy_string(s));
        CHECK(s == "hello");
        REQUIRE(parse_item({0x7f,0xff}).copy_string(s));
        CHECK(s.empty());
    }
    SECTION("text assembles chunked strings into custom string of char")
    {
        using char_allocator_type = mock_stateful_allocator<char>;
        using custom_string = std::basic_string<char, std::char_traits<char>, char_allocator_type>;
        char_allocator_type alloc(1);
        custom_string s(alloc);
        REQUIRE(parse_item({0x63,'a','b','c'}).copy_string(s));
        CHECK(s == "abc");
        REQUIRE(parse_item({0x7f,0x62,'h','e',0x63,'l','l','o',0xff}).copy_string(s));
        CHECK(s == "hello");
        REQUIRE(parse_item({0x7f,0xff}).copy_string(s));
        CHECK(s.empty());
    }
#if JSONCONS_HAS_CHAR8
    SECTION("text assembles chunked strings into custom string of char8_t")
    {
        using char_allocator_type = mock_stateful_allocator<char8_t>;
        using custom_string = std::basic_string<char8_t, std::char_traits<char8_t>, char_allocator_type>;
        char_allocator_type alloc(1);
        custom_string s(alloc);
        REQUIRE(parse_item({0x63,'a','b','c'}).copy_string(s));
        CHECK(s == u8"abc");
        REQUIRE(parse_item({0x7f,0x62,'h','e',0x63,'l','l','o',0xff}).copy_string(s));
        CHECK(s == u8"hello");
        REQUIRE(parse_item({0x7f,0xff}).copy_string(s));
        CHECK(s.empty());
    }
#endif

    SECTION("bytes assembles chunked strings")
    {
        std::vector<uint8_t> buffer;
        REQUIRE(parse_item({0x5f,0x41,0x01,0x42,0x02,0x03,0xff}).copy_byte_string(buffer));
        CHECK((buffer == std::vector<uint8_t>{0x01,0x02,0x03}));
    }
#if defined (JSONCONS_HAS_STD_BYTE)
    SECTION("bytes assembles chunked strings into std::vector<std::byte>")
    {
        std::vector<std::byte> buffer;
        REQUIRE(parse_item({0x5f,0x41,0x01,0x42,0x02,0x03,0xff}).copy_byte_string(buffer));
        CHECK((buffer == std::vector<std::byte>{std::byte(0x01),std::byte(0x02),std::byte(0x03)}));
    }
#endif
    SECTION("the destination is untouched on kind mismatch")
    {
        std::string s = "sentinel";
        CHECK_FALSE(parse_item({0x41,0x01}).copy_string(s));
        CHECK(s == "sentinel");

        std::vector<uint8_t> buffer = {0xaa};
        CHECK_FALSE(parse_item({0x61,'a'}).copy_byte_string(buffer));
        CHECK((buffer == std::vector<uint8_t>{0xaa}));
    }
}

TEST_CASE("cbor ondemand string chunks")
{
    SECTION("a definite string has no children; its content is in place")
    {
        std::vector<uint8_t> data = {0x63,'a','b','c'};
        CHECK(parse_item(data).children().empty());
        cbor::ondemand::access_result<jsoncons::span<const uint8_t>> r;
        CHECK_FALSE((r = parse_item(data).get_byte_string()));
        cbor::ondemand::access_result<jsoncons::string_view> r2;
        REQUIRE((r2 = parse_item(data).get_string()));
        CHECK(reinterpret_cast<const uint8_t*>((*r2).data()) == data.data() + 1);
        CHECK((*r2).size() == 3);
    }

    SECTION("an indefinite string's children are its chunks")
    {
        std::vector<uint8_t> data = {0x7f,0x62,'h','e',0x63,'l','l','o',0xff};
        std::vector<std::size_t> sizes;
        for (cbor::ondemand::cbor_item chunk : parse_item(data).children())
        {
            CHECK(chunk.type() == cbor::ondemand::cbor_type::text_string);
            CHECK_FALSE(chunk.indefinite());
            cbor::ondemand::access_result<jsoncons::string_view> r;
            REQUIRE((r = chunk.get_string()));
            sizes.push_back((*r).size());
        }
        CHECK((sizes == std::vector<std::size_t>{2,3}));

        CHECK(parse_item({0x5f,0xff}).children().empty());
        CHECK_FALSE(parse_item({0x5f,0x41,0x01,0xff}).children().empty());
    }

    SECTION("scalars have no children")
    {
        CHECK(parse_item({0x01}).children().empty());
        CHECK(parse_item({0xf5}).children().empty());
    }
}

TEST_CASE("cbor::ondemand validate_utf8")
{
    SECTION("well-formed UTF-8 passes")
    {
        std::vector<uint8_t> data1 = {0x63, 'a', 'b', 'c'};
        auto item_result1 = cbor::ondemand::read_item(data1,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result1);
        CHECK(cbor::ondemand::validate_utf8(*item_result1));

        std::vector<uint8_t> data2 = {0x62, 0xc3, 0xa9};
        auto item_result2 = cbor::ondemand::read_item(data2,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result2);
        CHECK(cbor::ondemand::validate_utf8(*item_result2));

        std::vector<uint8_t> data3 = {0x7f, 0x62, 0xc3, 0xa9, 0x61, 'a', 0xff};
        auto item_result3 = cbor::ondemand::read_item(data3,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result3);
        CHECK(cbor::ondemand::validate_utf8(*item_result3));
    }

    SECTION("ill-formed UTF-8 is rejected")
    {
        std::vector<uint8_t> data1 = {0x62,0xc3,0x28};
        auto item_result1 = cbor::ondemand::read_item(data1,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result1);
        CHECK_FALSE(cbor::ondemand::validate_utf8(*item_result1));

        std::vector<uint8_t> data2 = {0x61,0x80};
        auto item_result2 = cbor::ondemand::read_item(data2,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result2);
        CHECK_FALSE(cbor::ondemand::validate_utf8(*item_result2));
    }

    SECTION("a multibyte sequence may not straddle chunks")
    {
        // RFC 8949 3.2.3
        std::vector<uint8_t> data1 = {0x7f, 0x61, 0xc3, 0x61, 0xa9, 0xff};
        auto item_result1 = cbor::ondemand::read_item(data1,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result1);
        CHECK_FALSE(cbor::ondemand::validate_utf8(*item_result1));
    }

    SECTION("non-text items are not valid text")
    {
        std::vector<uint8_t> data1 = {0x01};
        auto item_result1 = cbor::ondemand::read_item(data1,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result1);
        CHECK_FALSE(cbor::ondemand::validate_utf8(*item_result1));

        std::vector<uint8_t> data2 = {0x41,0x61};
        auto item_result2 = cbor::ondemand::read_item(data2,
            cbor::ondemand::read_options().validate_utf8(false));
        REQUIRE(item_result2);
        CHECK_FALSE(cbor::ondemand::validate_utf8(*item_result2));
    }
}

TEST_CASE("cbor ondemand validate_text")
{
    SECTION("well-formed UTF-8 passes")
    {
        std::vector<uint8_t> data1 = {0x63,'a','b','c'};
        CHECK(parse_item(data1).get_string());
        std::vector<uint8_t> data2 = {0x62,0xc3,0xa9};
        CHECK(parse_item(data2).get_string());
        std::vector<uint8_t> data3 = {0x7f,0x62,0xc3,0xa9,0x61,'a',0xff};
        std::string buf;
        CHECK(parse_item(data3).copy_string(buf));
    }

    SECTION("ill-formed UTF-8 is rejected")
    {
        std::vector<uint8_t> data1 = {0x62, 0xc3, 0x28};

        CHECK(parse_errc(data1) == cbor::cbor_errc::invalid_utf8);   // invalid utf8

        //CHECK(parse_item(data1).get_string().error_or(cbor::ondemand::access_error{}).code() == cbor::ondemand::access_errc::invalid_utf8);
        //std::vector<uint8_t> data2 = {0x61, 0x80};
        //CHECK(parse_item(data2).get_string().error_or(cbor::ondemand::access_error{}).code() == cbor::ondemand::access_errc::invalid_utf8);
    }

    SECTION("a multibyte sequence may not straddle chunks")
    {
        // RFC 8949 3.2.3
        std::vector<uint8_t> data1 = {0x7f,0x61,0xc3,0x61,0xa9,0xff};

        CHECK(parse_errc(data1) == cbor::cbor_errc::invalid_utf8);   // invalid utf8

        //std::string buf;
        //CHECK(parse_item(data1).copy_string(buf).error_or(cbor::ondemand::access_error{}).code() == cbor::ondemand::access_errc::invalid_utf8);
    }

    SECTION("non-text items are not valid text")
    {
        std::vector<uint8_t> data1 = {0x01};
        CHECK(parse_item(data1).get_string().error_or(cbor::ondemand::access_error{}).code() == cbor::ondemand::access_errc::type_mismatch);
        std::vector<uint8_t> data2 = {0x41,0x61};
        CHECK(parse_item(data2).get_string().error_or(cbor::ondemand::access_error{}).code() == cbor::ondemand::access_errc::type_mismatch);
    }
}

TEST_CASE("cbor ondemand item children")
{
    SECTION("array children are checked items in order")
    {
        std::vector<uint8_t> data = {0x83,0x01,0x82,0x02,0x03,0x63,'a','b','c'};   // [1,[2,3],"abc"]
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());

        std::vector<cbor::ondemand::cbor_item> children;
        for (cbor::ondemand::cbor_item child : result.value().children())
        {
            children.push_back(child);
        }
        REQUIRE(children.size() == 3);
        CHECK(children[0].major_type() == cbor::cbor_major_type::unsigned_integer);
        CHECK(children[0].type() == cbor::ondemand::cbor_type::unsigned_integer);
        CHECK(children[0].argument() == 1);
        CHECK(children[1].type() == cbor::ondemand::cbor_type::array);
        CHECK(children[1].encoded_bytes().data() == data.data() + 2);
        CHECK(children[1].encoded_bytes().size() == 3);
        CHECK(children[2].type() == cbor::ondemand::cbor_type::text_string);
        cbor::ondemand::access_result<jsoncons::string_view> r1;
        CHECK((r1 = children[2].get_string()));
        CHECK(*r1 == "abc");

        std::vector<uint64_t> nested;
        for (cbor::ondemand::cbor_item grandchild : children[1].children())
        {
            cbor::ondemand::access_result<uint64_t> r;
            REQUIRE((r = grandchild.get_uint64()));
            nested.push_back(*r);
        }
        REQUIRE(nested.size() == 2);
        CHECK(nested[0] == 2);
        CHECK(nested[1] == 3);
    }

    SECTION("map children alternate keys and values")
    {
        const std::vector<std::vector<uint8_t>> maps = {
            {0xa2,0x01,0x02,0x03,0x04},
            {0xbf,0x01,0x02,0x03,0x04,0xff}
        };
        for (const auto& data : maps)
        {
            auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
            REQUIRE(result.has_value());
            std::vector<uint64_t> values;
            for (cbor::ondemand::cbor_item child : result.value().children())
            {
                cbor::ondemand::access_result<uint64_t> r;
                REQUIRE((r = child.get_uint64()));
                values.push_back(*r);
            }
            REQUIRE(values.size() == 4);
            CHECK(values[0] == 1);
            CHECK(values[1] == 2);
            CHECK(values[2] == 3);
            CHECK(values[3] == 4);
        }
    }

    SECTION("empty containers and non-containers have no children")
    {
        const std::vector<std::vector<uint8_t>> values = {
            {0x01}, {0x63,'a','d','a'}, {0x80}, {0x9f,0xff}, {0xa0}, {0xbf,0xff}
        };
        for (const auto& data : values)
        {
            auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
            REQUIRE(result.has_value());
            CHECK(result.value().children().empty());
            CHECK(result.value().children().begin() == cbor::ondemand::cbor_item::child_iterator());
        }
    }

    SECTION("indefinite container children stop at the break")
    {
        std::vector<uint8_t> data = {0x9f,0x01,0x81,0x02,0xff};   // [_ 1,[2]]
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());
        std::size_t count = 0;
        for (cbor::ondemand::cbor_item child : result.value().children())
        {
            (void)child;
            ++count;
        }
        CHECK(count == 2);
    }

    SECTION("a deep child is measured past 32 open containers")
    {
        const std::size_t depth = 100;
        std::vector<uint8_t> data = {0x82};          // [deep, 7]
        data.insert(data.end(), depth, 0x81);
        data.push_back(0x01);
        data.push_back(0x07);
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data), 
            cbor::ondemand::read_options{}.max_nesting_depth(200));
        REQUIRE(result.has_value());
        auto it = result.value().children().begin();
        REQUIRE(it != cbor::ondemand::cbor_item::child_iterator());
        CHECK((*it).encoded_bytes().size() == depth + 1);
        ++it;
        REQUIRE(it != cbor::ondemand::cbor_item::child_iterator());
        cbor::ondemand::access_result<uint64_t> r;
        CHECK((r = (*it).get_uint64()));
        CHECK(*r == 7);
        ++it;
        CHECK(it == cbor::ondemand::cbor_item::child_iterator());
    }

    SECTION("children are measured across mixed definite and indefinite nesting")
    {
        // [[1, [_ 2, [3]], 4], {_ 5: [_ ]}, [[[6]]], 7]
        std::vector<uint8_t> data = {0x84,
            0x83,0x01,0x9f,0x02,0x81,0x03,0xff,0x04,
            0xbf,0x05,0x9f,0xff,0xff,
            0x81,0x81,0x81,0x06,
            0x07};
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());
        std::vector<std::size_t> offsets;
        std::vector<std::size_t> sizes;
        for (cbor::ondemand::cbor_item child : result.value().children())
        {
            offsets.push_back(static_cast<std::size_t>(child.encoded_bytes().data() - data.data()));
            sizes.push_back(child.encoded_bytes().size());
        }
        CHECK((offsets == std::vector<std::size_t>{1,9,14,18}));
        CHECK((sizes == std::vector<std::size_t>{8,5,4,1}));
    }

    SECTION("the last child of a definite container ends where its parent does")
    {
        // [1, {"a": [2, 3]}] then trailing bytes
        std::vector<uint8_t> data = {0x82,0x01,0xa1,0x61,'a',0x82,0x02,0x03,0x01,0x02};
        auto result = cbor::ondemand::read_sequence(jsoncons::span<const uint8_t>(data));
        REQUIRE(result.has_value());
        cbor::ondemand::cbor_item last = result.value().head;
        std::size_t levels = 0;
        while (!last.children().empty())
        {
            for (cbor::ondemand::cbor_item child : last.children())
            {
                last = child;
            }
            ++levels;
        }
        CHECK(levels == 3);
        CHECK(last.encoded_bytes().data() == data.data() + 7);
        CHECK(last.encoded_bytes().size() == 1);
    }
}

TEST_CASE("cbor ondemand map_view::at tests")
{
    SECTION("test 1")
    {
        const std::vector<uint8_t> data = {
    0x83,       // Array with 3 elements
    0x01,       // Value: 1
    0x02,       // Value: 2
    0x03        // Value: 3
        };

        auto result = cbor::ondemand::read_item(data);
        REQUIRE(result);
        auto map_view = (*result).as_map();
        auto bar = map_view.at(jsoncons::string_view("bar"));
        REQUIRE_FALSE(bar);
        CHECK(cbor::ondemand::access_errc::key_not_found == bar.error().code());

        auto r = map_view.at(4u);
        REQUIRE_FALSE(r);
        CHECK(cbor::ondemand::access_errc::key_not_found == r.error().code());
    }

    SECTION("mapped item by string key")
    {
        const std::vector<uint8_t> data = {
    0xA3,                         // Map with 3 key-value pairs
    0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
    0x01,                         // Value: 1
    0x63, 0x62, 0x61, 0x72,       // Key: "bar"
    0x02,                         // Value: 2
    0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
    0x03                          // Value: 3
        };

        auto result = cbor::ondemand::read_item(data);
        REQUIRE(result);
        auto map_view = (*result).as_map();
        auto bar = map_view.at("bar");
        REQUIRE(bar);
        auto val = (*bar).get_uint64();
        REQUIRE(val);
        CHECK(2 == *val);
    }

    SECTION("mapped item by unsigned integer key")
    {
        const std::vector<uint8_t> data = {
    0xA3,       // Map with 3 key-value pairs
    0x01,       // Key: unsigned integer 1
    0x0A,       // Value: 10
    0x02,       // Key: unsigned integer 2
    0x14,       // Value: 20
    0x03,       // Key: unsigned integer 3
    0x18, 0x1E  // Value: 30
        };

        auto result = cbor::ondemand::read_item(data);
        REQUIRE(result);
        auto map_view = (*result).as_map();
        auto bar_result = map_view.at(2u);
        REQUIRE(bar_result);
        auto val = (*bar_result).get_uint64();
        REQUIRE(val);
        CHECK(20 == *val);
    }
}

TEST_CASE("cbor ondemand map_view::find tests")
{
    SECTION("test 1")
    {
        const std::vector<uint8_t> data = {
    0x83,       // Array with 3 elements
    0x01,       // Value: 1
    0x02,       // Value: 2
    0x03        // Value: 3
        };

        auto result = cbor::ondemand::read_item(data);
        REQUIRE(result);
        auto map_view = (*result).as_map();
        auto it1 = map_view.find(map_view.begin(), jsoncons::string_view("bar"));
        REQUIRE(it1 == map_view.end());

        auto it2 = map_view.find(map_view.begin(), 4u);
        REQUIRE(it2 == map_view.end());
    }

    SECTION("mapped item by string key")
    {
        const std::vector<uint8_t> data = {
    0xA3,                         // Map with 3 key-value pairs
    0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
    0x01,                         // Value: 1
    0x63, 0x62, 0x61, 0x72,       // Key: "bar"
    0x02,                         // Value: 2
    0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
    0x03                          // Value: 3
        };

        auto result = cbor::ondemand::read_item(data);
        REQUIRE(result);
        auto map_view = (*result).as_map();
        auto it = map_view.find(map_view.begin(), "bar");
        REQUIRE(it != map_view.end());
        auto val = (*it).second.get_uint64();
        REQUIRE(val);
        CHECK(2 == *val);
    }

    SECTION("mapped item by string key with hint")
    {
        const std::vector<uint8_t> data = {
    0xA3,                         // Map with 3 key-value pairs
    0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
    0x01,                         // Value: 1
    0x63, 0x62, 0x61, 0x72,       // Key: "bar"
    0x02,                         // Value: 2
    0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
    0x03                          // Value: 3
        };

        auto result = cbor::ondemand::read_item(data);
        REQUIRE(result);
        auto map_view = (*result).as_map();
        auto it = map_view.find("bar");
        REQUIRE(it != map_view.end());
        auto val = (*it).second.get_uint64();
        REQUIRE(val);
        CHECK(2 == *val);
        it = map_view.find(it, "baz");
        REQUIRE(it != map_view.end());
        val = (*it).second.get_uint64();
        REQUIRE(val);
        CHECK(3 == *val);
        it = map_view.find(it, "foo");
        REQUIRE(it != map_view.end());
        val = (*it).second.get_uint64();
        REQUIRE(val);
        CHECK(1 == *val);
    }

    SECTION("mapped item by unsigned integer key")
    {
        const std::vector<uint8_t> data = {
    0xA3,       // Map with 3 key-value pairs
    0x01,       // Key: unsigned integer 1
    0x0A,       // Value: 10
    0x02,       // Key: unsigned integer 2
    0x14,       // Value: 20
    0x03,       // Key: unsigned integer 3
    0x18, 0x1E  // Value: 30
        };

        auto result = cbor::ondemand::read_item(data);
        REQUIRE(result);
        auto map_view = (*result).as_map();
        auto it = map_view.find(map_view.begin(), 2u);
        REQUIRE(it != map_view.end());
        auto val = (*it).second.get_uint64();
        REQUIRE(val);
        CHECK(20 == *val);
    }
}

TEST_CASE("cbor ondemand get_decimal_fraction tests")
{
    SECTION("bigdecimal with negative exponent and positive integer mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC4,             // Tag 4: decimal fraction
    0x82,             // Array of 2 elements
    0x21,             // Exponent: -2
    0x19, 0x30, 0x39  // Mantissa: 12345
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_decimal_fraction();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == -2));
        auto mantissa = (*big).mantissa.get_int64();
        REQUIRE(mantissa);
        CHECK(12345 == *mantissa);
    }
    SECTION("bigdecimal with negative exponent and negative integer mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC4,             // Tag 4: decimal fraction
    0x82,             // Array of 2 elements
    0x03,             // Exponent: +3
    0x39, 0x30, 0x38  // Mantissa: -12345
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_decimal_fraction();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == 3));
        auto mantissa = (*big).mantissa.get_int64();
        REQUIRE(mantissa);
        CHECK(-12345 == *mantissa);
    }
    SECTION("bigdecimal with negative exponent and bignum mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC4, // Tag 4: decimal fraction
    0x82, // Array of 2 elements
    0x24, // Exponent: -5
    0xC3, // Tag 3: negative bignum
    0x4B, // Byte string of 11 bytes
    0x01, 0x05, 0x6E, 0x0F,
    0x36, 0xA6, 0x44, 0x3D,
    0xE2, 0xDF, 0x78
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_decimal_fraction();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == -5));
        auto mantissa = (*big).mantissa.get_byte_string();
        REQUIRE(mantissa);
        CHECK(std::equal(data.begin() + 5, data.end(),
            (*mantissa).begin(),(*mantissa).end()));
    }
    SECTION("bigdecimal with positive exponent and bignum mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC4, // Tag 4: decimal fraction
    0x82, // Array of 2 elements
    0x03, // Exponent: +3
    0xC2, // Tag 2: positive bignum
    0x49, // Byte string of 9 bytes
    0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_decimal_fraction();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == 3));
        auto mantissa = (*big).mantissa.get_byte_string();
        REQUIRE(mantissa);
        CHECK(std::equal(data.begin() + 5, data.end(),
            (*mantissa).begin(),(*mantissa).end()));
    }
}

TEST_CASE("cbor ondemand get_bigfloat tests")
{
    SECTION("bigfloat with negative exponent and positive integer mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC5,             // Tag 4: decimal fraction
    0x82,             // Array of 2 elements
    0x21,             // Exponent: -2
    0x19, 0x30, 0x39  // Mantissa: 12345
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_bigfloat();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == -2));
        auto mantissa = (*big).mantissa.get_int64();
        REQUIRE(mantissa);
        CHECK(12345 == *mantissa);
    }
    SECTION("bigfloat with negative exponent and negative integer mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC5,             // Tag 4: decimal fraction
    0x82,             // Array of 2 elements
    0x03,             // Exponent: +3
    0x39, 0x30, 0x38  // Mantissa: -12345
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_bigfloat();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == 3));
        auto mantissa = (*big).mantissa.get_int64();
        REQUIRE(mantissa);
        CHECK(-12345 == *mantissa);
    }
    SECTION("bigfloat with negative exponent and bignum mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC5, // Tag 4: decimal fraction
    0x82, // Array of 2 elements
    0x24, // Exponent: -5
    0xC3, // Tag 3: negative bignum
    0x4B, // Byte string of 11 bytes
    0x01, 0x05, 0x6E, 0x0F,
    0x36, 0xA6, 0x44, 0x3D,
    0xE2, 0xDF, 0x78        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_bigfloat();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == -5));
        auto mantissa = (*big).mantissa.get_byte_string();
        REQUIRE(mantissa);
        CHECK(std::equal(data.begin() + 5, data.end(),
            (*mantissa).begin(),(*mantissa).end()));
    }
    SECTION("bigfloat with positive exponent and bignum mantissa")
    {
        const std::vector<uint8_t> data = {
    0xC5, // Tag 4: decimal fraction
    0x82, // Array of 2 elements
    0x03, // Exponent: +3
    0xC2, // Tag 2: positive bignum
    0x49, // Byte string of 9 bytes
    0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_bigfloat();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK(((*big).exponent == 3));
        auto mantissa = (*big).mantissa.get_byte_string();
        REQUIRE(mantissa);
        CHECK(std::equal(data.begin() + 5, data.end(),
            (*mantissa).begin(),(*mantissa).end()));
    }
}

TEST_CASE("cbor ondemand get_bignum tests")
{
    SECTION("positive bignum")
    {
        const std::vector<uint8_t> data = {
    0xC2, // Tag 2: positive bignum
    0x49, // Byte string of 9 bytes
    0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_bignum();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK_FALSE((*big).is_negative);
        auto bytes = (*big).argument;
        CHECK(std::equal(data.begin() + 2, data.end(),
            bytes.begin(),bytes.end()));
    }
    SECTION("negative bignum")
    {
        const std::vector<uint8_t> data = {
    0xC3, // Tag 3: negative bignum
    0x49, // Byte string of 9 bytes
    0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_bignum();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK((*big).is_negative);
        auto bytes = (*big).argument;
        CHECK(std::equal(data.begin() + 2, data.end(),
            bytes.begin(),bytes.end()));
    }
    SECTION("positive bignum, two tags")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x64,  // Tag 100 (outer tag)
    0xC2,        // Tag 2 (positive bignum)
    0x49,        // Byte string, length 9
    0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
        };

        auto item = cbor::ondemand::read_item(data);
        REQUIRE(item);
        auto big = (*item).get_bignum();
        if (!big)
        {
            std::cout << big.error().message() << "\n";
        }
        REQUIRE(big);
        CHECK_FALSE((*big).is_negative);
        auto bytes = (*big).argument;
        CHECK(std::equal(data.begin() + 4, data.end(),
            bytes.begin(),bytes.end()));
    }
}

TEST_CASE("cbor::ondemand map_view tests")
{
    SECTION("test 1")
    {
        const std::vector<uint8_t> data = {
            0xA3,                         // Map with 3 key-value pairs
            0x63, 0x66, 0x6F, 0x6F,       // Key: "foo"
            0x01,                         // Value: 1
            0x63, 0x62, 0x61, 0x72,       // Key: "bar"
            0x02,                         // Value: 2
            0x63, 0x62, 0x61, 0x7A,       // Key: "baz"
            0x03                          // Value: 3
        };

        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        cbor::ondemand::cbor_item item = *item_result;
        for (auto member : item.as_map())
        {
            auto str_result = member.second.get_string();
            if (str_result)
            {
                //std::cout << *str_result << "\n";
            }
        }
        /*auto bar = (*itemresult).at(jsoncons::string_view("bar"));
        REQUIRE_FALSE(bar);
        CHECK(cbor::ondemand::access_errc::invalid_type == bar.error().code());

        auto r = (*result).at(4u);
        REQUIRE_FALSE(r);
        CHECK(cbor::ondemand::access_errc::result_out_of_range == r.error().code());
        */
    }
}

TEST_CASE("cbor::ondemand reading stops at the end of a bare tag head")
{
    SECTION("a lone tag head fails with unexpected_eof")
    {
        std::vector<uint8_t> data = {0xc0};
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::unexpected_eof);
    }

    SECTION("the result does not depend on bytes past the span")
    {
        // One tag byte, but the span covers only that byte. A correct scan may
        // not look at backing[1], so every trailing value gives the same error.
        for (uint8_t trailing : {uint8_t(0x00), uint8_t(0x60), uint8_t(0xc0)})
        {
            std::vector<uint8_t> backing = {0xc0, trailing};
            jsoncons::span<const uint8_t> in(backing.data(), 1);
            auto result = cbor::ondemand::read_item(in);
            REQUIRE_FALSE(result.has_value());
            CHECK(result.error().code() == cbor::cbor_errc::unexpected_eof);
        }
    }

    SECTION("a tag head missing its item inside a container also stops")
    {
        std::vector<uint8_t> data = {0x81,0xc0};
        auto result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code() == cbor::cbor_errc::unexpected_eof);
    }
}

TEST_CASE("cbor::ondemand copy_typed_array tests")
{
    SECTION("Tag 67: uint64_t big-endian definite length")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x43,             // Tag 67: uint64_t big-endian
    0x58, 0x18,             // Byte string, 24 bytes

    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x01, // Element 1

    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x02, // Element 2

    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x03  // Element 3
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::uint64 == item.element_type());
        std::vector<uint64_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE(r);
        REQUIRE(3 == vec.size());
        std::vector<uint64_t> expected = {
            1,  
            2,  
            3   
        };
        CHECK(expected == vec);
    }
    SECTION("tag 0x46 (little-endian uint32_t), encoded as an indefinite-length byte string with three chunks.")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x46,             // Tag 70: uint32_t little-endian
    0x5F,                   // Indefinite-length byte string

    0x46,                   // Chunk 1: 6 bytes
    0x44, 0x33, 0x22, 0x11, // First value
    0x88, 0x77,             // Second value (first half)

    0x42,                   // Chunk 2: 2 bytes
    0x66, 0x55,             // Second value (second half)

    0x44,                   // Chunk 3: 4 bytes
    0xCC, 0xBB, 0xAA, 0x99, // Third value

    0xFF                    // Break
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::uint32 == item.element_type());
        std::vector<uint32_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE(r);
        REQUIRE(3 == vec.size());
        std::vector<uint32_t> expected = {
            287454020,  
            1432778632,  
            2578103244   
        };

        CHECK(expected == vec);
    }
    SECTION("tag 0x46 (little-endian uint32_t), into container of int64_t.")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x46,             // Tag 70: uint32_t little-endian
    0x5F,                   // Indefinite-length byte string

    0x46,                   // Chunk 1: 6 bytes
    0x44, 0x33, 0x22, 0x11, // First value
    0x88, 0x77,             // Second value (first half)

    0x42,                   // Chunk 2: 2 bytes
    0x66, 0x55,             // Second value (second half)

    0x44,                   // Chunk 3: 4 bytes
    0xCC, 0xBB, 0xAA, 0x99, // Third value

    0xFF                    // Break
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::uint32 == item.element_type());
        std::vector<int64_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE(r);
        REQUIRE(3 == vec.size());
        std::vector<int64_t> expected = {
            287454020,  
            1432778632,  
            2578103244   
        };

        CHECK(expected == vec);
    }
    SECTION("tag 0x52 (big-endian IEEE 754 64-bit floating-point, double), encoded as an indefinite-length byte string with three chunks.")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x52,             // Tag 82: float64 big-endian
    0x5F,                   // Indefinite-length byte string

    0x4C,                   // Chunk 1: 12 bytes
    0x3F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, // First value: 1.5
    0xC0, 0x02, 0x00, 0x00, // Second value (first half)

    0x44,                   // Chunk 2: 4 bytes
    0x00, 0x00, 0x00, 0x00, // Second value (second half)

    0x48,                   // Chunk 3: 8 bytes
    0x40, 0x09, 0x21, 0xFB,
    0x54, 0x44, 0x2D, 0x18, // Third value: pi

    0xFF                    // Break
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float64 == item.element_type());
        std::vector<double> vec;
        auto r = item.copy_typed_array(vec);
        if (!r)
        {
            std::cout << r.error().message() << "";
        }
        REQUIRE(r);
        REQUIRE(3 == vec.size());
        std::vector<double> expected = {
    1.5,
    -2.25,
    3.141592653589793
        };

        CHECK(expected == vec);
    }
    SECTION("tag 0x56 (little-endian IEEE 754 64-bit floating-point), encoded as an indefinite-length byte string with three chunks.")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x56,             // Tag 86: float64 little-endian
    0x5F,                   // Indefinite-length byte string

    0x4C,                   // Chunk 1: 12 bytes
    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xF8, 0x3F, // First value: 1.5
    0x00, 0x00, 0x00, 0x00, // Second value (first half)

    0x44,                   // Chunk 2: 4 bytes
    0x00, 0x00, 0x02, 0xC0, // Second value (second half)

    0x48,                   // Chunk 3: 8 bytes
    0x18, 0x2D, 0x44, 0x54,
    0xFB, 0x21, 0x09, 0x40, // Third value: pi

    0xFF                    // Break
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float64 == item.element_type());
        std::vector<double> vec;
        auto r = item.copy_typed_array(vec);
        if (!r)
        {
            std::cout << r.error().message() << "";
        }
        REQUIRE(r);
        REQUIRE(3 == vec.size());
        std::vector<double> expected = {
    1.5,
    -2.25,
    3.141592653589793
        };

        CHECK(expected == vec);
    }
    SECTION("tag 0x50 (big-endian IEEE 754 16-bit floating-point (binary16)), encoded as an indefinite-length byte string with three chunks (1).")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x50, // Tag 80: float16 big-endian
    0x5F,       // Indefinite-length byte string

    0x43,       // Chunk 1: 3 bytes
    0x3E, 0x00, // First value: 1.5
    0xC0,       // Second value (first byte)

    0x41,       // Chunk 2: 1 byte
    0x80,       // Second value (second byte)

    0x42,       // Chunk 3: 2 bytes
    0x42, 0x48, // Third value: pi (rounded)

    0xFF        // Break
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float16 == item.element_type());
        std::vector<float> vec;
        auto r = item.copy_typed_array(vec);
        if (!r)
        {
            std::cout << r.error().message() << "";
        }
        REQUIRE(r);
        REQUIRE(3 == vec.size());
        const std::vector<float> expected = {
            1.5f,
            -2.25f,
            3.140625f
        };
        CHECK(expected == vec);
    }
    SECTION("A big-endian CBOR typed array of IEEE 754 binary16 (half-precision) floating-point values uses tag 80, into vector<double>")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x50,       // Tag 80 (float16, big-endian)
            0x52,             // Byte string, 18 bytes (9 elements)

            0xFB, 0xFF,       // -65504 (lowest finite value)
            0xC0, 0x80,       // -2.25
            0x80, 0x00,       // -0.0
            0x00, 0x00,       //  0.0
            0x00, 0x01,       //  2^-24 (smallest positive subnormal) 5.9604644775390625e-8
            0x04, 0x00,       //  2^-14 (smallest positive normal) 6.103515625e-5
            0x3E, 0x00,       //  1.5
            0x42, 0x40,       //  3.125
            0x7B, 0xFF        //  65504 (largest finite value)
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float16 == item.element_type());
        std::vector<double> vec;
        auto r = item.copy_typed_array(vec);
        if (!r)
        {
            std::cout << r.error().message() << "";
        }
        REQUIRE(r);
        std::vector<double> expected = {
            -65504.0,
            -2.25,
            -0.0,
            0.0,
            5.96046e-08,
            6.10352e-05,
            1.5,
            3.125,
            65504.0
        };
        REQUIRE(expected.size() == vec.size());
        for (std::size_t i = 0; i < vec.size(); ++i)
        {
            CHECK(expected[i] == Approx(vec[i]).epsilon(0.00001));
        }
    }
#if defined(__STDCPP_FLOAT16_T__) && (__STDCPP_FLOAT16_T__ == 1)
    SECTION("A big-endian CBOR typed array of IEEE 754 binary16 (half-precision) floating-point values uses tag 80, into vector<std::float16_t>")
    {
        std::cout << "float16_t\n";
        const std::vector<uint8_t> data = {
            0xD8, 0x50,       // Tag 80 (float16, big-endian)
            0x52,             // Byte string, 18 bytes (9 elements)

            0xFB, 0xFF,       // -65504 (lowest finite value)
            0xC0, 0x80,       // -2.25
            0x80, 0x00,       // -0.0
            0x00, 0x00,       //  0.0
            0x00, 0x01,       //  2^-24 (smallest positive subnormal) 5.9604644775390625e-8
            0x04, 0x00,       //  2^-14 (smallest positive normal) 6.103515625e-5
            0x3E, 0x00,       //  1.5
            0x42, 0x40,       //  3.125
            0x7B, 0xFF        //  65504 (largest finite value)
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float16 == item.element_type());
        std::vector<double> vec;
        auto r = item.copy_typed_array(vec);
        if (!r)
        {
            std::cout << r.error().message() << "";
        }
        REQUIRE(r);
        std::vector<double> expected = {
            -65504.0,
            -2.25,
            -0.0,
            0.0,
            5.96046e-08,
            6.10352e-05,
            1.5,
            3.125,
            65504.0
        };
        REQUIRE(expected.size() == vec.size());
        for (std::size_t i = 0; i < vec.size(); ++i)
        {
            CHECK(expected[i] == Approx(vec[i]).epsilon(0.00001));
        }
    }
#endif
    SECTION("little-endian CBOR float16 typed array uses tag 84 (0x54), into vector<double>")
    {
            const std::vector<uint8_t> data = {
                0xD8, 0x54,       // Tag 84 (float16, little-endian)
                0x52,             // Byte string, 18 bytes (9 elements)

                0xFF, 0xFB,       // -65504 (lowest finite value)
                0x80, 0xC0,       // -2.25
                0x00, 0x80,       // -0.0
                0x00, 0x00,       //  0.0
                0x01, 0x00,       //  0.000000059604644775390625
                0x00, 0x04,       //  0.00006103515625
                0x00, 0x3E,       //  1.5
                0x40, 0x42,       //  3.125
                0xFF, 0x7B        //  65504 (largest finite value)
            };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float16 == item.element_type());
        std::vector<double> vec;
        auto r = item.copy_typed_array(vec);
        if (!r)
        {
            std::cout << r.error().message() << "";
        }
        REQUIRE(r);
        std::vector<double> expected = {
            -65504.0,
            -2.25,
            -0.0,
            0.0,
            5.96046e-08,
            6.10352e-05,
            1.5,
            3.125,
            65504.0
        };
        REQUIRE(expected.size() == vec.size());
        for (std::size_t i = 0; i < vec.size(); ++i)
        {
            CHECK(expected[i] == Approx(vec[i]).epsilon(0.00001));
        }
    }
    SECTION("little-endian CBOR float16 typed array uses tag 84 (0x54), indefinite, into vector<double>")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x54,       // Tag 84 (float16, little-endian)
            0x5F,             // Indefinite-length byte string

                0x46,         // Chunk, 6 bytes
                0xFF, 0xFB,   // -65504 (lowest finite value)
                0x80, 0xC0,   // -2.25
                0x00, 0x80,   // -0.0

                0x46,         // Chunk, 6 bytes
                0x00, 0x00,   //  0.0
                0x01, 0x00,   //  0.000000059604644775390625
                0x00, 0x04,   //  0.00006103515625

                0x46,         // Chunk, 6 bytes
                0x00, 0x3E,   //  1.5
                0x40, 0x42,   //  3.125
                0xFF, 0x7B,   //  65504 (largest finite value)

            0xFF              // Break
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float16 == item.element_type());
        std::vector<double> vec;
        auto r = item.copy_typed_array(vec);
        if (!r)
        {
            std::cout << r.error().message() << "";
        }
        REQUIRE(r);
        std::vector<double> expected = {
            -65504.0,
            -2.25,
            -0.0,
            0.0,
            5.96046e-08,
            6.10352e-05,
            1.5,
            3.125,
            65504.0
        };
        REQUIRE(expected.size() == vec.size());
        for (std::size_t i = 0; i < vec.size(); ++i)
        {
            CHECK(expected[i] == Approx(vec[i]).epsilon(0.00001));
        }
    }
    SECTION("float widening test")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x51,             // Tag 81: float32 big-endian
            0x58, 0x24,             // Byte string, 36 bytes (9 elements)

            0xFF, 0x7F, 0xFF, 0xFF, // Lowest finite value
            0xC0, 0x10, 0x00, 0x00, // -2.25
            0x80, 0x00, 0x00, 0x00, // -0.0
            0x00, 0x00, 0x00, 0x00, //  0.0
            0x00, 0x00, 0x00, 0x01, // Smallest positive subnormal
            0x00, 0x80, 0x00, 0x00, // Smallest positive normal
            0x3F, 0xC0, 0x00, 0x00, //  1.5
            0x40, 0x49, 0x0F, 0xDB, //  pi (rounded)
            0x7F, 0x7F, 0xFF, 0xFF  // Largest finite value
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::float32 == item.element_type());
        std::vector<double> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE(r);
        std::vector<double> expected = {
            -3.40282347e+38,
            -2.25,
            -0,
            0,
            1.40129846e-45,
            1.17549435e-38,
            1.5,
            3.14159274,
            3.40282347e+38
        };
        REQUIRE(expected.size() == vec.size());
        for (std::size_t i = 0; i < vec.size(); ++i)
        {
            CHECK(expected[i] == Approx(vec[i]).epsilon(0.0000001));
        }
    }
    SECTION("integer widening test")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x49, // Tag 73: int16 big-endian
            0x4A,       // Byte string, 10 bytes (5 elements)

            0x80, 0x00, // -32768
            0xFF, 0xD6, // -42
            0x00, 0x00, // 0
            0x00, 0x2A, // 42
            0x7F, 0xFF  // 32767
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::int16 == item.element_type());
        std::vector<int32_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE(r);
        std::vector<int32_t> expected = {
            -32768,
            -42,
            0,
            42,
            32767
        };
        REQUIRE(expected == vec);
    }
    SECTION("typed array of uint64 within range of int64")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x43, // Tag 67: uint64, big-endian
            0x5F,       // Indefinite-length byte string

            0x4B,       // Chunk 1: 11 bytes
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00,

            0x4D,       // Chunk 2: 13 bytes
            0x00, 0x00, 0x00, 0x00, 0x2A,
            0x00, 0x00, 0x00, 0x01, 0x2A, 0x05, 0xF2, 0x00,

            0x45,       // Chunk 3: 5 bytes
            0x7F, 0xFF, 0xFF, 0xFF, 0xFF,

            0x4B,       // Chunk 4: 11 bytes
            0xFF, 0xFF, 0xFE,
            0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,

            0xFF        // Break
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::uint64 == item.element_type());
        std::vector<int64_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE(r);
        std::vector<int64_t> expected = {
            0ll,
            42ll,
            5000000000ll,
            9223372036854775806ll,
            9223372036854775807ll,
        };
        REQUIRE(expected == vec);
    }
    SECTION("typed array of uint64 outside range of int64")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x43, // Tag 67: uint64, big-endian
            0x5F,       // Indefinite-length byte string

            0x4B,       // Chunk 1: 11 bytes
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00,

            0x4D,       // Chunk 2: 13 bytes
            0x00, 0x00, 0x00, 0x00, 0x2A,
            0x00, 0x00, 0x00, 0x01, 0x2A, 0x05, 0xF2, 0x00,

            0x45,       // Chunk 3: 5 bytes
            0x80, 0x00, 0x00, 0x00, 0x00,

            0x4B,       // Chunk 4: 11 bytes
            0x00, 0x00, 0x00,
            0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,

            0xFF        // Break
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::uint64 == item.element_type());
        std::vector<int64_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE_FALSE(r);
    }
    SECTION("typed array of int32 within range of uint32")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x4A, // Tag 74: int32, big-endian
            0x54,       // Byte string of 20 bytes

            0x00, 0x00, 0x00, 0x00, // 0
            0x00, 0x00, 0x00, 0x2A, // 42
            0x00, 0x01, 0x86, 0xA0, // 100000
            0x7F, 0xFF, 0xFF, 0xFE, // 2147483646
            0x7F, 0xFF, 0xFF, 0xFF  // 2147483647
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::int32 == item.element_type());
        std::vector<uint32_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE(r);
        std::vector<uint32_t> expected = {
            0,
            42,
            100000,
            2147483646,
            2147483647
        };
        REQUIRE(expected == vec);
    }
    SECTION("typed array of int32 outside range of uint32")
    {
        const std::vector<uint8_t> data = {
            0xD8, 0x4A, // Tag 74: int32, big-endian
            0x54,       // Byte string of 20 bytes

            0x00, 0x00, 0x00, 0x00, // 0
            0x00, 0x00, 0x00, 0x2A, // 42
            0xFF, 0xFE, 0x79, 0x60, // -100000
            0x7F, 0xFF, 0xFF, 0xFE, // 2147483646
            0x7F, 0xFF, 0xFF, 0xFF  // 2147483647
        };
        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::typed_array == item.type());
        REQUIRE(cbor::typed_array_type::int32 == item.element_type());
        std::vector<uint32_t> vec;
        auto r = item.copy_typed_array(vec);
        REQUIRE_FALSE(r);
    }
}

TEST_CASE("cbor::ondemand copy_array tests")
{
    SECTION("Big-endian float32 (tag 81), dest float")
    {
        const std::vector<uint8_t> data = {
    0x83,                          // Array of 3 elements
    0xFA, 0x3F, 0x80, 0x00, 0x00, //  1.0f
    0xFA, 0x40, 0x20, 0x00, 0x00, //  2.5f
    0xFA, 0xC0, 0x70, 0x00, 0x00  // -3.75f
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::array == item.type());
        std::vector<float> vec;
        auto r = item.copy_array(vec);
        REQUIRE(r);
        std::vector<float> expected = {
            1.0f, 2.5f, -3.75f
        };
        CHECK(expected == vec);
    }
    SECTION("Big-endian float32, dest double")
    {
        const std::vector<uint8_t> data = {
    0x83,                          // Array of 3 elements
    0xFA, 0x3F, 0x80, 0x00, 0x00, //  1.0f
    0xFA, 0x40, 0x20, 0x00, 0x00, //  2.5f
    0xFA, 0xC0, 0x70, 0x00, 0x00  // -3.75f
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::array == item.type());
        std::vector<double> vec;
        auto r = item.copy_array(vec);
        REQUIRE(r);
        std::vector<double> expected = {
            1.0f, 2.5f, -3.75f
        };
        CHECK(expected == vec);
    }
    SECTION("Big-endian float64, dest double")
    {
        const std::vector<uint8_t> data = {
            0x83, // Array of 3 elements

            // 1.0
            0xFB, 0x3F, 0xF0, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0x00,

            // 2.5
            0xFB, 0x40, 0x04, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0x00,

            // -3.75
            0xFB, 0xC0, 0x0E, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0x00
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::array == item.type());
        std::vector<double> vec;
        auto r = item.copy_array(vec);
        REQUIRE(r);
        std::vector<double> expected = {
            1.0, 2.5, -3.75
        };
        CHECK(expected == vec);
    }
    SECTION("Array of int32 (big endian), dest int32_t")
    {
        const std::vector<uint8_t> data = {
            0x83,                          // Array of 3 elements
            0x1A, 0x00, 0x00, 0x00, 0x64, //  100
            0x1A, 0x00, 0x00, 0x00, 0xC8, //  200
            0x3A, 0x00, 0x00, 0x01, 0x2B  // -300
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::array == item.type());
        std::vector<int32_t> vec;
        auto r = item.copy_array(vec);
        REQUIRE(r);
        std::vector<int32_t> expected = {
            100, 200, -300
        };
        CHECK(expected == vec);
    }
    SECTION("Array of int64 (big endian), dest int64_t")
    {
        const std::vector<uint8_t> data = {
            0x83, // Array of 3 elements

            // 100
            0x1B, 0x00, 0x00, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0x64,

            // 200
            0x1B, 0x00, 0x00, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0xC8,

            // -300
            0x3B, 0x00, 0x00, 0x00, 0x00,
                  0x00, 0x00, 0x01, 0x2B
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::array == item.type());
        std::vector<int64_t> vec;
        auto r = item.copy_array(vec);
        REQUIRE(r);
        std::vector<int64_t> expected = {
            100, 200, -300
        };
        CHECK(expected == vec);
    }
    SECTION("Array of uint64 (big endian), dest uint64_t")
    {
        const std::vector<uint8_t> data = {
            0x83, // Array of 3 elements

            // 100
            0x1B, 0x00, 0x00, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0x64,

            // 200
            0x1B, 0x00, 0x00, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0xC8,

            // 300
            0x1B, 0x00, 0x00, 0x00, 0x00,
                  0x00, 0x00, 0x01, 0x2C
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::array == item.type());
        std::vector<uint64_t> vec;
        auto r = item.copy_array(vec);
        REQUIRE(r);
        std::vector<uint64_t> expected = {
            100, 200, 300
        };
        CHECK(expected == vec);
    }
    SECTION("Array of float32 and float64, dest double")
    {
        const std::vector<uint8_t> data = {
            0x83, // Array of 3 elements

            // float32: 1.0f
            0xFA, 0x3F, 0x80, 0x00, 0x00,

            // float64: 2.5
            0xFB, 0x40, 0x04, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0x00,

            // float64: -3.75
            0xFB, 0xC0, 0x0E, 0x00, 0x00,
                  0x00, 0x00, 0x00, 0x00
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::array == item.type());
        std::vector<double> vec;
        auto r = item.copy_array(vec);
        REQUIRE(r);
        std::vector<double> expected = {
            1.0f, 2.5, -3.75
        };
        CHECK(expected == vec);
    }

    SECTION("copy_array_boolean")
    {
        const std::vector<uint8_t> data = {
            0x89, // Array of 9 elements
            0xF5, // true
            0xF4, // false
            0xF4, // false
            0xF5, // true
            0xF5, // true
            0xF4, // false
            0xF5, // true
            0xF4, // false
            0xF5  // true
        };

        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(item.is_array());

        std::vector<bool> expected = {
            true, false, false, true, true, false, true, false, true
        };

        std::vector<bool> vec = {false, false};
        auto r = item.copy_array(vec);
        REQUIRE(r);
        CHECK(vec == expected);
    }
    SECTION("copy_array_string")
    {
        const std::vector<uint8_t> data = {
            0x84,                         // Array of 4 elements

            0x65,                         // "Hello"
            0x48, 0x65, 0x6C, 0x6C, 0x6F,

            0x60,                         // Empty string

            0x7F,                         // Indefinite-length text string
            0x65,                         // "Hello"
            0x48, 0x65, 0x6C, 0x6C, 0x6F,
            0x66,                         // " world"
            0x20, 0x77, 0x6F, 0x72, 0x6C, 0x64,
            0xFF,                         // Break

            0x63,                         // "a\0b"
            0x61, 0x00, 0x62
        };

        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(item.is_array());

        const std::vector<std::string> expected = {
            "Hello",
            "",
            "Hello world",
            std::string("a\0b", 3)
        };

        std::vector<std::string> vec = {"old value"};
        auto r = item.copy_array(vec);
        REQUIRE(r);
        CHECK(expected == vec);
    }
    SECTION("copy_array_byte_string")
    {
        const std::vector<uint8_t> data = {
            0x84,                   // Array of 4 elements

            0x43,                   // Byte string of 3 bytes
            0x01, 0x02, 0x03,

            0x40,                   // Empty byte string

            0x5F,                   // Indefinite-length byte string
            0x42,                   // Chunk 1: 2 bytes
            0x04, 0x05,
            0x43,                   // Chunk 2: 3 bytes
            0x06, 0x07, 0x08,
            0xFF,                   // Break

            0x43,                   // Byte string of 3 bytes
            0x00, 0xFF, 0x00
        };

        auto item_result = cbor::ondemand::read_item(data);
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(item.is_array());

        const std::vector<std::vector<uint8_t>> expected = {
            {0x01, 0x02, 0x03},
            {},
            {0x04, 0x05, 0x06, 0x07, 0x08},
            {0x00, 0xFF, 0x00}
        };

        std::vector<std::vector<uint8_t>> vec = {{0xAA, 0xBB}};
        auto r = item.copy_array(vec);
        REQUIRE(r);
        CHECK(vec == expected);
    }
}

TEST_CASE("cbor::ondemand multi_dim_array tests")
{
    SECTION("Tag 40: row major storage")
    {
        const std::vector<uint8_t> data = {
    0xD8, 0x28,             // Tag 40: row-major
    0x82,                   // Array of 2 elements
    0x82, 0x02, 0x03,       // Dimensions [2, 3]
    0xD8, 0x52,             // Tag 82: float64 BE
    0x58, 0x30,             // Byte string: 48 bytes

    0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 1.0
    0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 2.0
    0x40, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 3.0
    0x40, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 4.0
    0x40, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 5.0
    0x40, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 6.0
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::multi_dim_array == item.type());

        auto value_result = item.get_multi_array();
        REQUIRE(value_result);

        auto value = *value_result;

        REQUIRE(cbor::array_layout::row_major == value.layout);
        std::vector<uint64_t> shape;
        value.shape.copy_array(shape);

        std::vector<uint64_t> expected_shape = {
            2,  
            3   
        };
        CHECK(expected_shape == shape);

        REQUIRE(value.elements.is_typed_array());
        std::vector<double> elements;
        value.elements.copy_typed_array(elements);
        std::vector<double> expected_elements = {
            1.0, 2.0, 3.0, 4.0, 5.0, 6.0
        };
        CHECK(expected_elements == elements);
    }

    SECTION("Tag 1040: column major storage")
    {
        const std::vector<uint8_t> data = {
    0xD9, 0x04, 0x10,       // Tag 1040: column-major
    0x82,                   // Classical array of 2 elements
    0x82, 0x02, 0x03,       // Dimensions [2, 3]
    0xD8, 0x52,             // Tag 82: float64 BE
    0x58, 0x30,             // Byte string: 48 bytes

    0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 1.0
    0x40, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 4.0
    0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 2.0
    0x40, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 5.0
    0x40, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 3.0
    0x40, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 6.0
        };

        auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
        REQUIRE(item_result);
        auto item = *item_result;
        REQUIRE(cbor::ondemand::cbor_type::multi_dim_array == item.type());

        auto value_result = item.get_multi_array();
        REQUIRE(value_result);

        auto value = *value_result;

        REQUIRE(cbor::array_layout::column_major == value.layout);
        REQUIRE(cbor::typed_array_type::float64 == value.elements.element_type());
        std::vector<uint64_t> shape;
        value.shape.copy_array(shape);

        std::vector<uint64_t> expected_shape = {
            2,  
            3   
        };
        CHECK(expected_shape == shape);

        REQUIRE(value.elements.is_typed_array());
        REQUIRE(cbor::typed_array_type::float64 == value.elements.element_type());
        std::vector<double> elements;
        value.elements.copy_typed_array(elements);
        std::vector<double> expected_elements = {
            1.0, 4.0, 2.0, 5.0, 3.0, 6.0
        };
        CHECK(expected_elements == elements);
    }
}

TEST_CASE("cbor::ondemand is_xxx(cbor_type) tests")
{
    SECTION("is_container")
    {
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::unsigned_integer));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::negative_integer));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::byte_string));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::text_string));
        CHECK(is_container(cbor::ondemand::cbor_type::array));
        CHECK(is_container(cbor::ondemand::cbor_type::map));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::simple));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::boolean));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::null));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::undefined));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::float16));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::float32));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::float64));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::bignum));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::bigdecimal));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::bigfloat));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::typed_array));
        CHECK_FALSE(is_container(cbor::ondemand::cbor_type::multi_dim_array));
    }
    SECTION("is_integer")
    {
        CHECK(is_integer(cbor::ondemand::cbor_type::unsigned_integer));
        CHECK(is_integer(cbor::ondemand::cbor_type::negative_integer));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::byte_string));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::text_string));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::array));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::map));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::simple));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::boolean));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::null));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::undefined));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::float16));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::float32));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::float64));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::bignum));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::bigdecimal));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::bigfloat));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::typed_array));
        CHECK_FALSE(is_integer(cbor::ondemand::cbor_type::multi_dim_array));
    }
    SECTION("is_floating_point")
    {
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::unsigned_integer));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::negative_integer));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::byte_string));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::text_string));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::array));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::map));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::simple));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::boolean));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::null));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::undefined));
        CHECK(is_floating_point(cbor::ondemand::cbor_type::float16));
        CHECK(is_floating_point(cbor::ondemand::cbor_type::float32));
        CHECK(is_floating_point(cbor::ondemand::cbor_type::float64));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::bignum));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::bigdecimal));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::bigfloat));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::typed_array));
        CHECK_FALSE(is_floating_point(cbor::ondemand::cbor_type::multi_dim_array));
    }
}

TEST_CASE("cbor::ondemand refactoring tests")
{
    SECTION("test1")
    {
        CHECK(parse({0x80}));
        CHECK(parse({0xa0}));
        CHECK(parse({0x81, 0x81, 0x80}));
        CHECK(parse({0x9f, 0xff}));
        CHECK(parse({0x82, 0x9f, 0x01, 0xff, 0x02}));
        CHECK(parse({0x9f, 0x81, 0x01, 0xff}));
        CHECK(parse({0xbf, 0x01, 0x80, 0xff}));
        CHECK_FALSE(parse({0xbf, 0x01, 0xff}));
        CHECK_FALSE(parse({0x81, 0xff}));
        CHECK_FALSE(parse({0x9f, 0xc0, 0xff}));
        CHECK(parse_errc({0x9f, 0x01}) == cbor::cbor_errc::unexpected_eof);
        CHECK(parse_errc({0x82, 0x01}) == cbor::cbor_errc::unexpected_eof);
        CHECK(parse({0x5f, 0x41, 0x01, 0xff}));
        CHECK_FALSE(parse({0x5f, 0x61, 0x61, 0xff}));
        CHECK(parse({0x18, 0x17}));
        CHECK_FALSE(parse({0xf8, 0x18}));
        CHECK(parse({0xc0, 0xc1, 0x01}));
        CHECK_FALSE(parse({0xff})); // standalone break
        CHECK_FALSE(parse({0xa1, 0x01, 0xff})); // Break in definite-length map
        CHECK_FALSE(parse({0xc0, 0xff})); // Break following a standalone tag
        CHECK_FALSE(parse({0xbf, 0xc0, 0xff})); // Break following a tag in map key position
    }
}


