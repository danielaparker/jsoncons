// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h" // test no inadvertant macro expansions
#endif

#include <jsoncons_ext/ubjson/ubjson_cursor.hpp>
#include <jsoncons_ext/ubjson/ubjson.hpp>

#include <jsoncons/json.hpp>
#include <jsoncons/json_encoder.hpp>
#include <jsoncons/tracing_json_visitor.hpp>
#include <common/throwing_allocator.hpp>

#include <catch/catch.hpp>
#include <sstream>
#include <vector>
#include <utility>
#include <ctime>

using namespace jsoncons;

TEST_CASE("ubjson_cursor reputon test")
{
    jsoncons::ojson j = jsoncons::ojson::parse(R"(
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

    std::vector<uint8_t> data;
    ubjson::encode_ubjson(j, data);

    SECTION("test 1")
    {
        ubjson::ubjson_bytes_cursor cursor(data);

        CHECK(jsoncons::staj_events::begin_object == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::key == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::string_value == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::key == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::begin_array == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::begin_object == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::key == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::string_value == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::key == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::string_value == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::key == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::string_value == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::key == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::double_value == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::end_object == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::end_array == cursor.current().event_type());
        cursor.next();
        CHECK(jsoncons::staj_events::end_object == cursor.current().event_type());
        cursor.next();
        CHECK(cursor.done());
    }
}

struct remove_mark_ubjson_filter
{
    bool reject_next_ = false;

    bool operator()(const jsoncons::staj_event& event, const jsoncons::ser_context&) 
    {
        if (event.event_type()  == jsoncons::staj_events::key &&
            event.get<jsoncons::string_view>() == "mark")
        {
            reject_next_ = true;
            return false;
        }
        else if (reject_next_)
        {
            reject_next_ = false;
            return false;
        }
        else
        {
            return true;
        }
    }
};

TEST_CASE("ubjson_cursor with filter tests")
{
    auto j = jsoncons::ojson::parse(R"(
    [
        {
            "enrollmentNo" : 100,
            "firstName" : "Tom",
            "lastName" : "Cochrane",
            "mark" : 55
        },
        {
            "enrollmentNo" : 101,
            "firstName" : "Catherine",
            "lastName" : "Smith",
            "mark" : 95
        },
        {
            "enrollmentNo" : 102,
            "firstName" : "William",
            "lastName" : "Skeleton",
            "mark" : 60
        }
    ]
    )");

    std::vector<uint8_t> data;
    ubjson::encode_ubjson(j, data);

    ubjson::ubjson_bytes_cursor cursor(data);

    auto filtered_c = cursor | remove_mark_ubjson_filter();

    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::begin_array);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::begin_object);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::uint64_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::string_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::string_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::end_object);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::begin_object);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::uint64_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::string_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::string_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::end_object);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::begin_object);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::uint64_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::string_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::key);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::string_value);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::end_object);
    filtered_c.next();
    REQUIRE_FALSE(filtered_c.done());
    CHECK(filtered_c.current().event_type() == jsoncons::staj_events::end_array);
    filtered_c.next();
    CHECK(filtered_c.done());
}

TEST_CASE("ubjson_parser reset", "")
{
    std::vector<uint8_t> input1 = {
        '[','U',0x01,'U',0x02,']', // array, uint8(1), uint8(2), end array
        '{','U',0x01,'c','U',0x04,'}' // map, "c", uint(4), end map
    };

    std::vector<uint8_t> input2 = {
        '{','U',0x01,'e','U',0x06,'}' // map, "e", uint(6), end map
    };

    jsoncons::json expected1 = jsoncons::json::parse(R"([1,2])");
    jsoncons::json expected2 = jsoncons::json::parse(R"({"c":4})");
    jsoncons::json expected3 = jsoncons::json::parse(R"({"e":6})");

    jsoncons::json_decoder<jsoncons::json> destination;
    ubjson::basic_ubjson_parser<jsoncons::bytes_source> parser{ input1 };
    std::error_code ec;

    SECTION("keeping same source")
    {
        parser.parse(destination, ec);
        REQUIRE_FALSE(ec);
        CHECK(destination.get_result() == expected1);

        destination.reset();
        parser.reset();
        parser.parse(destination, ec);
        CHECK_FALSE(ec);
        CHECK(parser.stopped());
        // TODO: This fails: CHECK(parser.done());
        CHECK(destination.get_result() == expected2);
    }

    SECTION("with different source")
    {
        parser.parse(destination, ec);
        REQUIRE_FALSE(ec);
        CHECK(destination.get_result() == expected1);

        destination.reset();
        parser.reset(input2);
        parser.parse(destination, ec);
        CHECK_FALSE(ec);
        CHECK(parser.stopped());
        // TODO: This fails: CHECK(parser.done());
        CHECK(destination.get_result() == expected3);
    }
}

TEST_CASE("ubjson_parser with tracing_json_visitor", "")
{
    std::ostringstream os;
    tracing_json_visitor visitor(os, "  ");
    std::vector<uint8_t> input{
        '{',
            'U',3,'f','o','o',
            '[',
                'U',42,
                'Z',
            ']',
        '}'
    };
    ubjson::basic_ubjson_parser<jsoncons::bytes_source> parser(input);
    std::error_code ec;
    parser.parse(visitor, ec);
    CHECK_FALSE(ec);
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

struct ubjson_bytes_cursor_reset_test_traits
{
    using cursor_type = ubjson::ubjson_bytes_cursor;
    using input_type = std::vector<uint8_t>;

    static void set_input(input_type& input, input_type bytes) {input = bytes;}
};

struct ubjson_stream_cursor_reset_test_traits
{
    using cursor_type = ubjson::ubjson_stream_cursor;

    // binary_stream_source::char_type is actually char, not uint8_t
    using input_type = std::istringstream;

    static void set_input(input_type& input, std::vector<uint8_t> bytes)
    {
        auto data = reinterpret_cast<const char*>(bytes.data());
        std::string s(data, bytes.size());
        input.str(s);
    }
};

TEMPLATE_TEST_CASE("ubjson_cursor reset test", "",
                   ubjson_bytes_cursor_reset_test_traits,
                   ubjson_stream_cursor_reset_test_traits)
{
    using traits = TestType;
    using input_type = typename traits::input_type;
    using cursor_type = typename traits::cursor_type;
    using source_type = typename cursor_type::source_type;

    SECTION("keeping same source")
    {
        std::error_code ec;
        input_type input;
        traits::set_input(input, {
            'S', 'U', 3, 'T', 'o', 'm', // string(3) "Tom"
            'i', 0x9c, // int8(-100)
            'Z' // null
        });
        source_type source(input);
        cursor_type cursor(std::move(source));

        REQUIRE_FALSE(cursor.done());
        CHECK(jsoncons::staj_events::string_value == cursor.current().event_type());
        CHECK(jsoncons::semantic_tag::none == cursor.current().tag());
        CHECK(std::string("Tom") == cursor.current().template get<std::string>());
        CHECK(cursor.current().template get<jsoncons::string_view>() ==
              jsoncons::string_view("Tom"));
        cursor.next();
        CHECK(cursor.done());

        cursor.reset();
        REQUIRE_FALSE(cursor.done());
        CHECK(jsoncons::staj_events::int64_value == cursor.current().event_type());
        CHECK(jsoncons::semantic_tag::none == cursor.current().tag());
        CHECK(-100 == cursor.current().template get<int>());
        cursor.next();
        CHECK(cursor.done());

        cursor.reset(ec);
        REQUIRE_FALSE(ec);
        REQUIRE_FALSE(cursor.done());
        CHECK(jsoncons::staj_events::null_value == cursor.current().event_type());
        CHECK(jsoncons::semantic_tag::none == cursor.current().tag());
        cursor.next(ec);
        REQUIRE_FALSE(ec);
        CHECK(cursor.done());
    }

    SECTION("with another source")
    {
        std::error_code ec;
        input_type input0;
        input_type input1;
        input_type input2;
        input_type input3;
        traits::set_input(input0, {});
        traits::set_input(input1, {'S', 'U', 3, 'T', 'o', 'm'}); // string(3) "Tom"
        traits::set_input(input2, {'A'}); // invalid type
        traits::set_input(input3, {'i', 0x9c}); // int8(-100)

        // Constructing cursor with blank input results in unexpected_eof
        // error because it eagerly parses the next event upon construction.
        cursor_type cursor(input0, ec);
        CHECK(ec == ubjson::ubjson_errc::unexpected_eof);
        CHECK_FALSE(cursor.done());

        // Reset to valid input1
        cursor.reset(input1);
        CHECK(jsoncons::staj_events::string_value == cursor.current().event_type());
        CHECK(jsoncons::semantic_tag::none == cursor.current().tag());
        CHECK(std::string("Tom") == cursor.current().template get<std::string>());
        CHECK(cursor.current().template get<jsoncons::string_view>() ==
              jsoncons::string_view("Tom"));
        ec = ubjson::ubjson_errc::success;
        REQUIRE_FALSE(cursor.done());
        cursor.next(ec);
        CHECK_FALSE(ec);
        CHECK(cursor.done());

        // Reset to invalid input2
        ec = ubjson::ubjson_errc::success;
        cursor.reset(input2, ec);
        CHECK(ec == ubjson::ubjson_errc::unknown_type);
        CHECK_FALSE(cursor.done());

        // Reset to valid input3
        ec = ubjson::ubjson_errc::success;
        cursor.reset(input3, ec);
        REQUIRE_FALSE(ec);
        CHECK(jsoncons::staj_events::int64_value == cursor.current().event_type());
        CHECK(jsoncons::semantic_tag::none == cursor.current().tag());
        CHECK(-100 == cursor.current().template get<int>());
        REQUIRE_FALSE(cursor.done());
        cursor.next(ec);
        CHECK_FALSE(ec);
        CHECK(cursor.done());
    }
}

TEST_CASE("ubjson_cursor exception safety on bad_alloc and parse errors")
{
    auto append_str = [](std::string& bytes, std::size_t declared_len, std::size_t actual_len, char c)
    {
        bytes.push_back('S');
        bytes.push_back('l');
        uint32_t v = static_cast<uint32_t>(declared_len);
        bytes.push_back(static_cast<char>((v >> 24) & 0xFF));
        bytes.push_back(static_cast<char>((v >> 16) & 0xFF));
        bytes.push_back(static_cast<char>((v >> 8) & 0xFF));
        bytes.push_back(static_cast<char>(v & 0xFF));
        bytes.append(actual_len, c);
    };

    SECTION("bad_alloc during next resets current event")
    {
        std::string bytes;
        bytes.push_back('[');
        bytes.push_back('#');
        bytes.push_back('U');
        bytes.push_back(2);
        append_str(bytes, 20000, 20000, 'a');
        append_str(bytes, 300000, 300000, 'b');

        int threw_count = 0;
        for (int cd = 0; cd <= 6; ++cd)
        {
            throwing_allocator_state state;
            std::istringstream is(bytes);
            ubjson::basic_ubjson_cursor<jsoncons::binary_stream_source, throwing_allocator<char>> cur(
                is, ubjson::ubjson_decode_options(), throwing_allocator<char>(&state));
            cur.next();
            REQUIRE(cur.current().event_type() == staj_events::string_value);
            REQUIRE(cur.current().get<std::string>().size() == 20000);

            state.countdown = cd;
            bool threw = false;
            try
            {
                cur.next();
            }
            catch (const std::bad_alloc&)
            {
                threw = true;
                ++threw_count;
            }
            state.countdown = -1;

            if (threw)
            {
                CHECK(cur.current().event_type() == staj_events::null_value);
                CHECK(cur.current().get<std::string>() == "null");
            }
        }
        CHECK(threw_count > 0);
    }

    SECTION("unexpected_eof during next resets stale string event")
    {
        std::string bytes;
        bytes.push_back('[');
        bytes.push_back('#');
        bytes.push_back('U');
        bytes.push_back(2);
        append_str(bytes, 20000, 20000, 'a');
        append_str(bytes, 300000, 50000, 'b'); // truncated after buffer reallocation

        std::istringstream is(bytes);
        ubjson::ubjson_stream_cursor cur(is);
        cur.next();
        REQUIRE(cur.current().event_type() == staj_events::string_value);
        REQUIRE(cur.current().get<std::string>().size() == 20000);

        std::error_code ec;
        cur.next(ec);
        CHECK(ec == ubjson::ubjson_errc::unexpected_eof);
        CHECK(cur.current().event_type() == staj_events::null_value);
        CHECK(cur.current().get<std::string>() == "null");
    }
}
