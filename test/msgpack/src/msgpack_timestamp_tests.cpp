// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h" // test no inadvertant macro expansions
#endif

#include <jsoncons_ext/msgpack/msgpack.hpp>
#include <jsoncons/json.hpp>

#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <limits>
#include <iostream>
#include <catch/catch.hpp>

using namespace jsoncons;
using namespace jsoncons::msgpack;

TEST_CASE("msgpack timestamp tests")
{
    SECTION("test 1")
    {
        std::vector<uint8_t> u = {0xce,0x5a,0x4a,0xf6,0xa5};
        uint64_t expected = decode_msgpack<uint64_t>(u);
        CHECK(expected == 1514862245);

        std::vector<uint8_t> input = {0xd6,0xff,0x5a,0x4a,0xf6,0xa5};
        auto r = decode_msgpack<uint64_t>(input);

        CHECK(expected == r);

        std::vector<uint8_t> output;
        jsoncons::json j = decode_msgpack<jsoncons::json>(input);
        encode_msgpack(j,output);
        CHECK(output == input);
    }
    SECTION("test 2")
    {
        std::vector<uint64_t> expected = {1514862245,678901234};

        std::vector<uint8_t> input = {0xd7,0xff,0xa1,0xdc,0xd7,0xc8,0x5a,0x4a,0xf6,0xa5};
        auto r = decode_msgpack<jsoncons::json>(input);
        std::cout << pretty_print(r) << "\n\n";

        //CHECK(expected == r);
    }
    SECTION("test 3")
    {
        std::vector<int64_t> expected = {-int64_t(2208988801),999999999};

        std::vector<uint8_t> input = {0xc7,0x0c,0xff,0x3b,0x9a,0xc9,0xff,0xff,0xff,0xff,0xff,0x7c,0x55,0x81,0x7f};
        auto r = decode_msgpack<jsoncons::json>(input);
        std::cout << pretty_print(r) << "\n\n";

        //CHECK(expected == r);

        //std::vector<uint8_t> output;
        //json j = decode_msgpack<jsoncons::json>(input);
        //encode_msgpack(j,output);
        //CHECK(output == input);
    }
    SECTION("test 4")
    {
        std::vector<uint64_t> expected = {2147483648,1};

        std::vector<uint8_t> input = {0xd7,0xff,0x00,0x00,0x00,0x04,0x80,0x00,0x00,0x00};
        auto r = decode_msgpack<jsoncons::json>(input);
        std::cout << r << "\n\n";

        //CHECK(expected == r);

        //std::vector<uint8_t> output;
        //json j = decode_msgpack<jsoncons::json>(input);
        //encode_msgpack(j,output);
        //CHECK(output == input);
    }

    SECTION("test 5")
    {
        std::vector<int64_t> expected = {-int64_t(2208988801),999999999};

        std::vector<uint8_t> input = {
            0xc7,0x0c,0xff, // timestamp 96
            0x3b,0x9a,0xc9,0xff, // 999999999 nanoseconds in 32-bit unsigned int
            0xff,0xff,0xff,0xff,0x7c,0x55,0x81,0x7f // -2208988801 seconds in 64-bit signed int
        };

        auto j = decode_msgpack<jsoncons::json>(input);
        std::cout << "j: " << j << "\n\n";
        auto milliseconds = j.as<std::chrono::milliseconds>();
        std::cout << "milliseconds elapsed since 1970-01-01 00:00:00 UTC: " << milliseconds.count() << "\n";

        std::vector<uint8_t> data;
        msgpack::encode_msgpack(milliseconds, data);
        std::cout << "MessagePack bytes:\n" << jsoncons::byte_string_view(data) << "\n\n";
        auto j2 = decode_msgpack<jsoncons::json>(data);
        std::cout << "j2: " << j2 << "\n\n";
    }
}

TEST_CASE("msgpack timestamps in an array or map")
{
    SECTION("array")
    {
        std::vector<uint8_t> input = {
            0x93, // array, length 3
              0xd6,0xff,0x5a,0x4a,0xf6,0xa5, // timestamp 32
              0xd7,0xff,0xa1,0xdc,0xd7,0xc8,0x5a,0x4a,0xf6,0xa5, // timestamp 64
              0xc7,0x0c,0xff,0x3b,0x9a,0xc9,0xff,0x00,0x00,0x00,0x3a,0xff,0xf4,0x41,0x7f // timestamp 96
        };
        auto j = decode_msgpack<jsoncons::json>(input);

        std::vector<uint8_t> output;
        encode_msgpack(j, output);
        CHECK(output == input);
    }
    SECTION("map")
    {
        std::vector<uint8_t> input = {
            0x82, // map, length 2
              0xa1,'a', // string, length 1
              0xd7,0xff,0xa1,0xdc,0xd7,0xc8,0x5a,0x4a,0xf6,0xa5, // timestamp 64
              0xa1,'b', // string, length 1
              0xc7,0x0c,0xff,0x3b,0x9a,0xc9,0xff,0x00,0x00,0x00,0x3a,0xff,0xf4,0x41,0x7f // timestamp 96
        };
        auto j = decode_msgpack<jsoncons::json>(input);

        std::vector<uint8_t> output;
        encode_msgpack(j, output);
        CHECK(output == input);
    }
    SECTION("strings tagged epoch_second, epoch_milli and epoch_nano")
    {
        std::vector<uint8_t> expected = {
            0x95, // array, length 5
              0xd6,0xff,0x00,0x00,0x00,0x01, // 1 second
              0xd7,0xff,0x77,0x35,0x94,0x00,0x00,0x00,0x00,0x01, // 1 second, 500000000 nanoseconds
              0xd7,0xff,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0x01, // 1 second, 1 nanosecond
              0xd6,0xff,0x00,0x00,0x00,0x00,
              0xd6,0xff,0x00,0x00,0x00,0x00
        };

        std::vector<uint8_t> output;
        msgpack_bytes_encoder encoder(output);
        encoder.begin_array(5);
        encoder.string_value("1", semantic_tag::epoch_second);
        encoder.string_value("1500", semantic_tag::epoch_milli);
        encoder.string_value("1000000001", semantic_tag::epoch_nano);
        encoder.string_value("0", semantic_tag::epoch_milli);
        encoder.string_value("0", semantic_tag::epoch_nano);
        encoder.end_array();
        encoder.flush();
        CHECK(output == expected);
    }
    SECTION("more timestamps than the length of the array")
    {
        std::vector<uint8_t> output;
        msgpack_bytes_encoder encoder(output);
        encoder.begin_array(1);
        encoder.string_value("1", semantic_tag::epoch_nano);
        encoder.string_value("2", semantic_tag::epoch_nano);
        REQUIRE_THROWS_WITH(encoder.end_array(), msgpack_error_category_impl().message((int)msgpack_errc::too_many_items).c_str());
    }
}

namespace {

template <typename Duration>
void check_timestamp(Duration duration, const std::vector<uint8_t>& expected)
{
    std::vector<uint8_t> output;
    encode_msgpack(duration, output);
    CHECK(output == expected);
    CHECK(decode_msgpack<Duration>(expected).count() == duration.count());

    // The decoded timestamp is a string tagged epoch_nano
    output.clear();
    encode_msgpack(decode_msgpack<jsoncons::json>(expected), output);
    CHECK(output == expected);
}

} // namespace

// The nanoseconds of a timestamp are always added to the seconds, also when the seconds are negative
TEST_CASE("msgpack timestamps before and after 1970")
{
    SECTION("milliseconds")
    {
        check_timestamp(std::chrono::milliseconds(500), {0xd7,0xff,0x77,0x35,0x94,0x00,0x00,0x00,0x00,0x00});
        check_timestamp(std::chrono::milliseconds(-1), {0xc7,0x0c,0xff,0x3b,0x8b,0x87,0xc0,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff});
        check_timestamp(std::chrono::milliseconds(-500), {0xc7,0x0c,0xff,0x1d,0xcd,0x65,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff});
        check_timestamp(std::chrono::milliseconds(-1000), {0xc7,0x0c,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff});
        check_timestamp(std::chrono::milliseconds(-1500), {0xc7,0x0c,0xff,0x1d,0xcd,0x65,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xfe});
    }
    SECTION("nanoseconds")
    {
        check_timestamp(std::chrono::nanoseconds(1), {0xd7,0xff,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0x00});
        check_timestamp(std::chrono::nanoseconds(-1), {0xc7,0x0c,0xff,0x3b,0x9a,0xc9,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff});
        check_timestamp(std::chrono::nanoseconds(-999999999), {0xc7,0x0c,0xff,0x00,0x00,0x00,0x01,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff});
        check_timestamp(std::chrono::nanoseconds(-1000000000), {0xc7,0x0c,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff});
        check_timestamp(std::chrono::nanoseconds(-1000000001), {0xc7,0x0c,0xff,0x3b,0x9a,0xc9,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xfe});
        check_timestamp((std::chrono::nanoseconds::min)(), {0xc7,0x0c,0xff,0x08,0xa7,0xf2,0x00,0xff,0xff,0xff,0xfd,0xda,0x3e,0x82,0xfb});
    }
    SECTION("unsigned integers tagged epoch_milli and epoch_nano")
    {
        std::vector<uint8_t> expected = {0xd7,0xff,0x77,0x35,0x94,0x00,0x00,0x00,0x00,0x01}; // 1 second, 500000000 nanoseconds

        std::vector<uint8_t> output;
        encode_msgpack(jsoncons::json(1500U, semantic_tag::epoch_milli), output);
        CHECK(output == expected);

        output.clear();
        encode_msgpack(jsoncons::json(1500000000U, semantic_tag::epoch_nano), output);
        CHECK(output == expected);
    }
    SECTION("strings tagged epoch_milli")
    {
        std::vector<uint8_t> output;
        encode_msgpack(jsoncons::json("-500", semantic_tag::epoch_milli), output);
        CHECK(output == std::vector<uint8_t>({0xc7,0x0c,0xff,0x1d,0xcd,0x65,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff}));

        output.clear();
        encode_msgpack(jsoncons::json("-1000", semantic_tag::epoch_milli), output);
        CHECK(output == std::vector<uint8_t>({0xc7,0x0c,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff}));
    }
    SECTION("1899-12-31T23:59:59.999999999Z")
    {
        std::vector<uint8_t> input = {
            0xc7,0x0c,0xff, // timestamp 96
            0x3b,0x9a,0xc9,0xff, // 999999999 nanoseconds in 32-bit unsigned int
            0xff,0xff,0xff,0xff,0x7c,0x55,0x81,0x7f // -2208988801 seconds in 64-bit signed int
        };

        CHECK(decode_msgpack<jsoncons::json>(input).as<std::string>() == "-2208988800000000001");
        CHECK(decode_msgpack<std::chrono::milliseconds>(input).count() == -int64_t(2208988800000));
        CHECK(decode_msgpack<std::chrono::seconds>(input).count() == -int64_t(2208988800));
    }
}

