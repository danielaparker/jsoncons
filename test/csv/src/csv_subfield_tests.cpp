// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h" // test no inadvertant macro expansions
#endif

#include <jsoncons_ext/csv/csv.hpp>
#include <jsoncons_ext/csv/csv.hpp>
#include <jsoncons/json_reader.hpp>
#include <jsoncons/json.hpp>

#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <iostream>
#include <catch/catch.hpp>

using namespace jsoncons;
using namespace jsoncons::literals;

TEST_CASE("test_n_objects")
{
    const std::string s = R"(calculationPeriodCenters,paymentCenters,resetCenters
NY;LON,TOR,LON
NY,LON,TOR;LON
"NY";"LON","TOR","LON"
"NY","LON","TOR";"LON"
)";
    auto options = csv::csv_options{}
        .assume_header(true)
        .subfield_delimiter(';');

    jsoncons::json expected = R"(
[
    {
        "calculationPeriodCenters": ["NY","LON"],
        "paymentCenters": "TOR",
        "resetCenters": "LON"
    },
    {
        "calculationPeriodCenters": "NY",
        "paymentCenters": "LON",
        "resetCenters": ["TOR","LON"]
    },
    {
        "calculationPeriodCenters": ["NY","LON"],
        "paymentCenters": "TOR",
        "resetCenters": "LON"
    },
    {
        "calculationPeriodCenters": "NY",
        "paymentCenters": "LON",
        "resetCenters": ["TOR","LON"]
    }
]
    )"_json;

    JSONCONS_TRY
    {
        jsoncons::json j = csv::decode_csv<jsoncons::json>(s,options);
        CHECK(expected == j);
        //std::cout << pretty_print(j) << '\n';
    }
    JSONCONS_CATCH (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
}

TEST_CASE("test_n_rows")
{
    const std::string s = R"(calculationPeriodCenters,paymentCenters,resetCenters
NY;LON,TOR,LON
NY,LON,TOR;LON
"NY";"LON","TOR","LON"
"NY","LON","TOR";"LON"
)";
    auto options = csv::csv_options{}
        .mapping_kind(csv::csv_mapping_kind::n_rows)
        .subfield_delimiter(';');

    jsoncons::json expected = R"(
[
    ["calculationPeriodCenters","paymentCenters","resetCenters"],
    [
        ["NY","LON"],"TOR","LON"
    ],
    ["NY","LON",
        ["TOR","LON"]
    ],
    [
        ["NY","LON"],"TOR","LON"
    ],
    ["NY","LON",
        ["TOR","LON"]
    ]
]
    )"_json;

    JSONCONS_TRY
    {
        jsoncons::json j = csv::decode_csv<jsoncons::json>(s,options);
        CHECK(expected == j);
        //std::cout << pretty_print(j) << '\n';
    }
    JSONCONS_CATCH (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
}

TEST_CASE("test_m_columns")
{
    const std::string s = R"(calculationPeriodCenters,paymentCenters,resetCenters
NY;LON,TOR,LON
NY,LON,TOR;LON
"NY";"LON","TOR","LON"
"NY","LON","TOR";"LON"
)";
    auto options = csv::csv_options{}
        .assume_header(true)
        .mapping_kind(csv::csv_mapping_kind::m_columns)
        .subfield_delimiter(';');

    jsoncons::json expected = R"(
{
    "calculationPeriodCenters": [
        ["NY","LON"],"NY",
        ["NY","LON"],"NY"
    ],
    "paymentCenters": ["TOR","LON","TOR","LON"],
    "resetCenters": ["LON",
        ["TOR","LON"],"LON",
        ["TOR","LON"]
    ]
}
    )"_json;

    jsoncons::json j = csv::decode_csv<jsoncons::json>(s,options);
    CHECK(expected == j);
}


TEST_CASE("test_m_columns empty subfield with ignore_empty_values")
{
    // An empty subfield under ignore_empty_values must not advance the column
    // cursor past the last column while a subfield array is open.
    auto options = csv::csv_options{}
        .assume_header(true)
        .mapping_kind(csv::csv_mapping_kind::m_columns)
        .subfield_delimiter('|')
        .ignore_empty_values(true);

    SECTION("leading empty subfield in last column")
    {
        const std::string s = "a\n|x\n";
        jsoncons::json expected = R"({"a":[["x"]]})"_json;
        jsoncons::json j = csv::decode_csv<jsoncons::json>(s, options);
        CHECK(expected == j);
    }
    SECTION("all subfields empty")
    {
        const std::string s = "a\n|\n";
        jsoncons::json expected = R"({"a":[[]]})"_json;
        jsoncons::json j = csv::decode_csv<jsoncons::json>(s, options);
        CHECK(expected == j);
    }
    SECTION("empty subfield in last of several columns")
    {
        const std::string s = "a,b\n1,|x\n";
        jsoncons::json expected = R"({"a":[1],"b":[["x"]]})"_json;
        jsoncons::json j = csv::decode_csv<jsoncons::json>(s, options);
        CHECK(expected == j);
    }
}

TEST_CASE("test_m_columns nested subfield array")
{
    // A subfield inside a column_types group opens a second array in the same
    // column, so only the outermost end_array may advance the column cursor.
    SECTION("single column")
    {
        auto options = csv::csv_options{}
            .assume_header(true)
            .mapping_kind(csv::csv_mapping_kind::m_columns)
            .subfield_delimiter(';')
            .column_types("[string]*");

        const std::string s = "a\nx;y\n";
        jsoncons::json expected = R"({"a":[[["x","y"]]]})"_json;
        jsoncons::json j = csv::decode_csv<jsoncons::json>(s, options);
        CHECK(expected == j);
    }
    SECTION("subfield in last of several columns")
    {
        auto options = csv::csv_options{}
            .assume_header(true)
            .mapping_kind(csv::csv_mapping_kind::m_columns)
            .subfield_delimiter(';')
            .column_types("string,[string]*");

        const std::string s = "a,b\np,x;y\n";
        jsoncons::json expected = R"({"a":["p"],"b":[[["x","y"]]]})"_json;
        jsoncons::json j = csv::decode_csv<jsoncons::json>(s, options);
        CHECK(expected == j);
    }
}

TEST_CASE("quoted subfield at EOF")
{
    const auto sub = csv::csv_options{}.subfield_delimiter(';');
    const auto sub_esc = csv::csv_options{}.subfield_delimiter(';').quote_escape_char('\\');
    const auto expected = R"([[1,["a","b"]]])"_json;

    SECTION("n_rows decode_csv")
    {
        auto r1 = csv::try_decode_csv<jsoncons::json>(std::string("1,a;\"b\""), sub);
        REQUIRE(r1);
        CHECK(*r1 == expected);

        auto r2 = csv::try_decode_csv<jsoncons::json>(std::string("1,a;\"b\" "), sub);
        REQUIRE(r2);
        CHECK(*r2 == expected);

        auto r3 = csv::try_decode_csv<jsoncons::json>(std::string("1,a;\"b\""), sub_esc);
        REQUIRE(r3);
        CHECK(*r3 == expected);
    }
    SECTION("n_rows csv_string_cursor")
    {
        const std::string inputs[] = { "1,a;\"b\"", "1,a;\"b\" ", "1,a;\"b\"" };
        const csv::csv_options opts[] = { sub, sub, sub_esc };
        for (std::size_t i = 0; i < 3; ++i)
        {
            std::error_code ec;
            csv::csv_string_cursor cursor(inputs[i], opts[i], ec);
            REQUIRE_FALSE(ec);
            jsoncons::json_decoder<jsoncons::json> decoder;
            for (; !cursor.done() && !ec; cursor.next(ec))
            {
                cursor.current().send_event(decoder, cursor.context(), ec);
            }
            REQUIRE_FALSE(ec);
            REQUIRE(decoder.is_valid());
            CHECK(decoder.get_result() == expected);
        }
    }
    SECTION("m_columns with quoted subfield at EOF")
    {
        const auto mcol_sub = csv::csv_options{}
            .assume_header(true)
            .mapping_kind(csv::csv_mapping_kind::m_columns)
            .subfield_delimiter(';');
        const auto mcol_expected = R"({"a":[1],"b":[["x","y"]]})"_json;

        auto r1 = csv::try_decode_csv<jsoncons::json>(std::string("a,b\n1,x;\"y\" "), mcol_sub);
        REQUIRE(r1);
        CHECK(*r1 == mcol_expected);

        std::error_code ec;
        csv::csv_string_cursor cursor("a,b\n1,x;\"y\"", mcol_sub, ec);
        REQUIRE_FALSE(ec);
        jsoncons::json_decoder<jsoncons::json> decoder;
        for (; !cursor.done() && !ec; cursor.next(ec))
        {
            cursor.current().send_event(decoder, cursor.context(), ec);
        }
        REQUIRE_FALSE(ec);
        REQUIRE(decoder.is_valid());
        CHECK(decoder.get_result() == mcol_expected);
    }
}
