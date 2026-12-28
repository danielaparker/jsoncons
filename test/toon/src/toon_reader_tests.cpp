// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <jsoncons_ext/toon/toon_reader.hpp>
#include <jsoncons/json_decoder.hpp>
#include <catch/catch.hpp>
#include <vector>
#include <utility>
#include <iostream> 

namespace toon = jsoncons::toon;

TEST_CASE("toon_reader parse_primitive")
{
    SECTION("2.5e0")
    {
        std::string str = "2.5e0";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("2.5" == decoder.get_result().as<std::string>());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("2.5E1")
    {
        std::string str = "2.5E1";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("25" == decoder.get_result().as<std::string>());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("2.5e2")
    {
        std::string str = "2.5e2";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("250" == decoder.get_result().as<std::string>());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("2.5E-0")
    {
        std::string str = "2.5E-0";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("2.5" == decoder.get_result().as<std::string>());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("2.5E-2")
    {
        std::string str = "2.5E-2";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("0.025" == decoder.get_result().as<std::string>());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("1.5000")
    {
        std::string str = "1.5000";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("1.5" == decoder.get_result().as_string());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("test 0e1")
    {
        std::string str = "0e1";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("0" == decoder.get_result().as_string());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("-0e1")
    {
        std::string str = "-0e1";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("0" == decoder.get_result().as_string());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("-05")
    {
        std::string str = "-05";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK(jsoncons::ojson{"-05"} == decoder.get_result());
        //std::cout << decoder.get_result() << "\n";
    }
    SECTION("-0")
    {
        std::string str = "-0";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK("0" == decoder.get_result().as_string());
    }
    SECTION("1e-18446744073709551615")
    {
        std::string str = "1e-18446744073709551615";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
    }
    SECTION("1e99999999999999999999999")
    {
        std::string str = "1e99999999999999999999999";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::parse_primitive(jsoncons::span<char>(&str[0], str.size()), decoder);
        REQUIRE(decoder.is_valid());
        CHECK(jsoncons::ojson{"1e99999999999999999999999"} == decoder.get_result());
    }
}

TEST_CASE("toon_reader util tests")
{
    /*SECTION("unescape_string")
    {
        auto result1 = toon::unescape_string(jsoncons::string_view(R"(hello\\nworld)"));
        REQUIRE(result1);
        CHECK(R"(hello\nworld)" == *result1);
        auto result2 = toon::unescape_string(jsoncons::string_view(R"(hello\\nworld)"));
        REQUIRE(result2);
        CHECK(R"(hello\nworld)" == *result2);
    }
    SECTION("find_unquoted_char")
    {
        std::size_t pos;

        pos = toon::find_unquoted_char(R"(context:)", 't');
        CHECK(3 == pos);
        pos = toon::find_unquoted_char(R"(a:b"c:d"e)", ':');
        CHECK(1 == pos);
        pos = toon::find_unquoted_char(R"(a"b:c"d:e)", ':',0);
        CHECK(7 == pos);
        pos = toon::find_unquoted_char(R"("a:b":c)", ':',0);
        CHECK(5 == pos);
    }
    SECTION("find_first_unquoted")
    {
        std::array<char,2> chars = {':',','};
        auto r1 = toon::find_first_unquoted(R"(a:b,c)", chars);
        CHECK(r1.first == 1);
        CHECK(r1.second == ':');
        auto r2 = toon::find_first_unquoted(R"(a"b:c",d)", chars);
        CHECK(r2.first == 6);
        CHECK(r2.second == ',');
    }
    SECTION("split_key_value")
    {
        auto r1 = toon::split_key_value(R"(a:b,c)");

        CHECK("a" == r1->first);
        CHECK("b,c" == r1->second);
        auto r2 = toon::split_key_value(R"("b:c":d)");
        REQUIRE(r2);
        CHECK(R"("b:c")" == r2->first);
        CHECK("d" == r2->second);
        auto r3 = toon::split_key_value(R"("b c" d)");
        REQUIRE_FALSE(r3);
        auto r4 = toon::split_key_value(R"( "b:c"  :   d  )");
        REQUIRE(r4);
        CHECK(R"("b:c")" == r4->first);
        CHECK("d" == r4->second);
    }*/
}

TEST_CASE("toon_reader read_lines tests")
{
    /*SECTION("read lines")
    {
        std::string data = R"(context:
  task: Our favorite hikes together
  location: Boulder
  season: spring_2025
friends[3]: ana,luis,sam
hikes[3]{id,name,distanceKm,elevationGain,companion,wasSunny}:
  1,Blue Lake Trail,7.5,320,ana,true
  2,Ridge Overlook,9.2,540,luis,false
  3,Wildflower Loop,5.1,180,sam,true)";

      jsoncons::json_decoder<jsoncons::json> decoder;
      toon::toon_string_reader reader(data, decoder);
      reader.read();  

      REQUIRE(0 == reader.blank_lines().size());
      REQUIRE(9 == reader.lines().size());
      CHECK(0 == reader.lines()[0].indent);
      CHECK(0 == reader.lines()[0].depth);
      CHECK("context:" == reader.lines()[0].content);
      CHECK(2 == reader.lines()[1].indent);
      CHECK(1 == reader.lines()[1].depth);
      CHECK("task: Our favorite hikes together" == reader.lines()[1].content);
      CHECK(2 == reader.lines()[2].indent);
      CHECK(1 == reader.lines()[2].depth);
      CHECK(2 == reader.lines()[3].indent);
      CHECK(1 == reader.lines()[3].depth);
      CHECK("season: spring_2025" == reader.lines()[3].content);
      CHECK(0 == reader.lines()[4].indent);
      CHECK(0 == reader.lines()[4].depth);
      CHECK(0 == reader.lines()[5].indent);
      CHECK(0 == reader.lines()[5].depth);
      CHECK(2 == reader.lines()[6].indent);
      CHECK(1 == reader.lines()[6].depth);
      CHECK(2 == reader.lines()[7].indent);
      CHECK(1 == reader.lines()[7].depth);
      CHECK(2 == reader.lines()[8].indent);
      CHECK(1 == reader.lines()[8].depth);

    }
    SECTION("with trailing spaces")
    {
        std::string data = R"(context: 
  task: Our favorite hikes together  
  location: Boulder   
  season: spring_2025 
friends[3]: ana,luis,sam   
hikes[3]{id,name,distanceKm,elevationGain,companion,wasSunny}:   
  1,Blue Lake Trail,7.5,320,ana,true  
  2,Ridge Overlook,9.2,540,luis,false  
  3,Wildflower Loop,5.1,180,sam,true    )";

        jsoncons::json_decoder<jsoncons::json> decoder;
        toon::toon_string_reader reader(data, decoder);
        reader.read();

        REQUIRE(0 == reader.blank_lines().size());
        REQUIRE(9 == reader.lines().size());
        CHECK(0 == reader.lines()[0].indent);
        CHECK(0 == reader.lines()[0].depth);
        CHECK("context:" == reader.lines()[0].content);
        CHECK(2 == reader.lines()[1].indent);
        CHECK(1 == reader.lines()[1].depth);
        CHECK("task: Our favorite hikes together" == reader.lines()[1].content);
        CHECK(2 == reader.lines()[2].indent);
        CHECK(1 == reader.lines()[2].depth);
        CHECK(2 == reader.lines()[3].indent);
        CHECK(1 == reader.lines()[3].depth);
        CHECK("season: spring_2025" == reader.lines()[3].content);
        CHECK(0 == reader.lines()[4].indent);
        CHECK(0 == reader.lines()[4].depth);
        CHECK(0 == reader.lines()[5].indent);
        CHECK(0 == reader.lines()[5].depth);
        CHECK(2 == reader.lines()[6].indent);
        CHECK(1 == reader.lines()[6].depth);
        CHECK(2 == reader.lines()[7].indent);
        CHECK(1 == reader.lines()[7].depth);
        CHECK(2 == reader.lines()[8].indent);
        CHECK(1 == reader.lines()[8].depth);

    }

    SECTION("parse_key")
    {
        std::string key;
        toon::parse_key(R"(" foo")", key);
        CHECK(R"( foo)" == key);
    }*/
}

TEST_CASE("toon_reader parse_delimited_values tests")
{
    SECTION("test 1")
    {
        std::string line = R"(a,b,c)";
        std::vector<jsoncons::string_view> values;
        CHECK(toon::parse_delimited_values(jsoncons::span<char>(&line[0], line.size()), ',', values));

        REQUIRE(3 == values.size());
        CHECK("a" == values[0]);
        CHECK("b" == values[1]);
        CHECK("c" == values[2]);
    }
    SECTION("test 2")
    {
        std::string line = R"(a,"b,c",d)";
        std::vector<jsoncons::string_view> values;
        CHECK(toon::parse_delimited_values(jsoncons::span<char>(&line[0], line.size()), ',', values));

        REQUIRE(3 == values.size());
        CHECK("a" == values[0]);
        CHECK("b,c" == values[1]);
        CHECK("d" == values[2]);
    }
    SECTION("test 3")
    {
        std::string line = R"("a,b",c)";
        std::vector<jsoncons::string_view> values;
        CHECK(toon::parse_delimited_values(jsoncons::span<char>(&line[0], line.size()), ',', values));

        REQUIRE(2 == values.size());
        CHECK("a,b" == values[0]);
        CHECK("c" == values[1]);

        /*for (const auto& value : values)
        {
            std::cout << value << "\n";
        }*/
    }
}
TEST_CASE("toon_reader parse_header tests")
{
    /*SECTION("test 1")
    {
        auto options = toon::toon_options{}
            .indent(2)
            .strict(true);

        std::string raw = R"([3]{id,name,distanceKm,elevationGain,companion,wasSunny}:
  1,Blue Lake Trail,7.5,320,ana,true
  2,Ridge Overlook,9.2,540,luis,false
  3,Wildflower Loop,5.1,180,sam,true)";
        auto r = toon::read_lines(raw, options);
        REQUIRE(r);

        std::vector<toon::parsed_line>& lines{*r};

        REQUIRE(4 == lines.size());
        
        auto result = toon::parse_header(lines[0].content);
        REQUIRE(result);
        REQUIRE(*result);
        jsoncons::optional<std::string>& key((*result)->key);
        std::size_t length = (*result)->length;
        char delimiter = (*result)->delimiter;
        std::vector<jsoncons::string_view>& fields{(*result)->fields};

        CHECK_FALSE(key);
        CHECK(',' == delimiter);
        REQUIRE(3 == length);
        REQUIRE(6 == fields.size());
        CHECK("id" == fields[0]);
        CHECK("name" == fields[1]);
        CHECK("distanceKm" == fields[2]);
        CHECK("elevationGain" == fields[3]);
        CHECK("companion" == fields[4]);
        CHECK("wasSunny" == fields[5]);

    }*/
}

TEST_CASE("toon_reader tests")
{
    SECTION("array of primitives")
    {
        auto expected = jsoncons::ojson::parse(R"([" foo", "baz" ,"bar ",1,true,false,null])");

        std::string data = R"([7]: " foo", baz ,"bar ",1,true,false,null)";

        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::toon_string_reader reader(data, decoder);
        reader.read();
        REQUIRE(decoder.is_valid());
        auto result = decoder.get_result();
        CHECK(expected == result);
        //std::cout << pretty_print(result) << "\n";
    }
    SECTION("tabular array")
    {
        auto expected = jsoncons::ojson::parse(R"([
  { "id": 1, "name": "Alice", "role": "admin" },
  { "id": 2, "name": "Bob", "role": "user" }
])");

        std::string data = R"([2]{id,name,role}:
  1,Alice,admin
  2,Bob,user)";

        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::toon_string_reader reader(data, decoder);
        reader.read();
        REQUIRE(decoder.is_valid());
        auto result = decoder.get_result();
        CHECK(expected == result);
        //std::cout << pretty_print(result) << "\n";
    }
    SECTION("list format with hyphen markers")
    {
            auto expected = jsoncons::ojson::parse(R"([
  1,
  { "a": 1 },
  "text"
])");

            std::string data = R"([3]:
  - 1
  - a: 1
  - text)";

            jsoncons::json_decoder<jsoncons::ojson> decoder;
            toon::toon_string_reader reader(data, decoder);
            reader.read();
            REQUIRE(decoder.is_valid());
            auto result = decoder.get_result();
            CHECK(expected == result);
    }
    SECTION("object")
    {
            auto expected = jsoncons::ojson::parse(R"({
    "task": "Our favorite hikes together",
    "location": "Boulder",
    "season": "spring_2025"
})");

            std::string data = R"(task: Our favorite hikes together
location: Boulder
season: spring_2025)";

            jsoncons::json_decoder<jsoncons::ojson> decoder;
            toon::toon_string_reader reader(data, decoder);
            reader.read();
            REQUIRE(decoder.is_valid());
            auto result = decoder.get_result();
            CHECK(expected == result);
            //std::cout << pretty_print(result) << "\n";
    }
    
    SECTION("nested objects")
    {
        auto expected = jsoncons::ojson::parse(R"({
  "orders": [
    {
      "orderId": "ORD-001",
      "customer": {
        "name": "Alice Chen",
        "email": "alice@example.com"
      },
      "items": [
        {
          "sku": "WIDGET-A",
          "quantity": 2,
          "price": 29.99
        },
        {
          "sku": "GADGET-B",
          "quantity": 1,
          "price": 49.99
        }
      ],
      "total": 109.97,
      "status": "shipped"
    },
    {
      "orderId": "ORD-002",
      "customer": {
        "name": "Bob Smith",
        "email": "bob@example.com"
      },
      "items": [
        {
          "sku": "THING-C",
          "quantity": 3,
          "price": 15
        }
      ],
      "total": 45,
      "status": "delivered"
    }
  ]
})");

        std::string data = R"(orders[2]:
  - orderId: ORD-001
    customer:
      name: Alice Chen
      email: alice@example.com
    items[2]{sku,quantity,price}:
      WIDGET-A,2,29.99
      GADGET-B,1,49.99
    total: 109.97
    status: shipped
  - orderId: ORD-002
    customer:
      name: Bob Smith
      email: bob@example.com
    items[1]{sku,quantity,price}:
      THING-C,3,15
    total: 45
    status: delivered)";

        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::toon_string_reader reader(data, decoder);
        reader.read();
        REQUIRE(decoder.is_valid());
        auto result = decoder.get_result();
        CHECK(expected == result);
        //std::cout << pretty_print(result) << "\n";
    }
    SECTION("parses list arrays with empty items")
    {
        auto expected = jsoncons::ojson::parse(R"({"items":["first","second",{}]})");

        std::string data = R"(items[3]:
  - first
  - second
  - )";

        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::toon_string_reader reader(data, decoder);
        reader.read();
        REQUIRE(decoder.is_valid());
        auto result = decoder.get_result();
        CHECK(expected == result);
        //std::cout << pretty_print(result) << "\n";
    }
    SECTION("parses objects containing arrays (including empty arrays) in list format")
    {
        auto expected = jsoncons::ojson::parse(R"({
        "items": [
          { "name": "Ada", "data": [] }
        ]
      })");

        std::string data = R"(items[1]:
  - name: Ada
    data[0]:)";

        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::toon_string_reader reader(data, decoder);
        reader.read();
        REQUIRE(decoder.is_valid());
        auto result = decoder.get_result();
        CHECK(expected == result);
        //std::cout << pretty_print(result) << "\n";
    }
    SECTION("parses root-level array mixing primitive, object, and array of objects in list format")
    {
        auto expected = jsoncons::ojson::parse(R"(["summary",{"id":1,"name":"Ada"},[{"id":2},{"status":"draft"}]])");

        std::string data = R"([3]:
  - summary
  - id: 1
    name: Ada
  - [2]:
    - id: 2
    - status: draft)";

        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::toon_string_reader reader(data, decoder);
        reader.read();
        REQUIRE(decoder.is_valid());
        auto result = decoder.get_result();
        CHECK(expected == result);
        //std::cout << pretty_print(expected) << "\n";
        //std::cout << pretty_print(result) << "\n";
    }
    SECTION("parses list items whose first field is a tabular array")
    {
        auto expected = jsoncons::ojson::parse(R"({
    "items": [
        {
            "users": [
                {
                    "id": 1,
                    "name": "Ada"
                },
                {
                    "id": 2,
                    "name": "Bob"
                }
            ]
        }
    ]
})");

        std::string data = R"(items[1]:
  - users[2]{id,name}:
      1,Ada
      2,Bob)";
        try
        {
            jsoncons::json_decoder<jsoncons::ojson> decoder;
            auto options = toon::toon_options{}.strict(true);
            toon::toon_string_reader reader(data, decoder, options);
            reader.read();
            REQUIRE(decoder.is_valid());
            auto result = decoder.get_result();
            CHECK(expected == result);
            //std::cout << pretty_print(expected) << "\n";
            //std::cout << pretty_print(result) << "\n";
        }
        catch (const std::exception& e)
        {
            std::cout << "Error: "  << e.what() << "\n";
        }
    }
    SECTION("list item field line with an array header but no key")
    {
        auto expected1 = jsoncons::ojson::parse(R"({"items":[{"a":1,"[2]":"x,y"}]})");
        auto expected2 = jsoncons::ojson::parse(R"({"items":[{"k":["v"],"[2]":"x,y"}]})");

        std::string data1 = "items[1]:\n  - a: 1\n    [2]: x,y";
        std::string data2 = "items[1]:\n  - k[1]: v\n    [2]: x,y";

        jsoncons::json_decoder<jsoncons::ojson> decoder1;
        toon::toon_string_reader reader1(data1, decoder1);
        REQUIRE(reader1.try_read());
        REQUIRE(decoder1.is_valid());
        CHECK(expected1 == decoder1.get_result());

        jsoncons::json_decoder<jsoncons::ojson> decoder2;
        toon::toon_string_reader reader2(data2, decoder2);
        REQUIRE(reader2.try_read());
        REQUIRE(decoder2.is_valid());
        CHECK(expected2 == decoder2.get_result());
    }
}


TEST_CASE("toon_reader errors")
{
    SECTION("indentation errors")
    {
        std::string expected = "Indent spaces must be exact multiple of indent size at line 2";

        std::string data = "a:\n   b: 1";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.strict(true);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE_FALSE(result);
        CHECK(expected == result.error().message());
        //std::cout << result.error().message() << "\n";
    }
    SECTION("blank lines")
    {
        std::string expected = "Blank lines not allowed inside arrays at line 3";

        std::string data = "items[3]:\n  - a\n\n  - b\n  - c";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.strict(true);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE_FALSE(result);
        CHECK(expected == result.error().message());
        //std::cout << result.error().message() << "\n";
    }
    SECTION("test1")
    {
        std::string expected = "Inline array length mismatch at line 1";

        std::string data = R"(tags[2]: a,b,c)";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.strict(true);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE_FALSE(result);
        CHECK(expected == result.error().message());
    }
}

TEST_CASE("toon_reader tab indentation in non-strict mode")
{
    SECTION("tab indented key")
    {
        auto expected = jsoncons::ojson::parse(R"({"a":{"b":1}})");

        std::string data = "a:\n\tb: 1";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.strict(false);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE(result);
        REQUIRE(decoder.is_valid());
        CHECK(expected == decoder.get_result());
    }
    SECTION("tab indented blank line")
    {
        auto expected = jsoncons::ojson::parse(R"({"a":1,"b":2})");

        std::string data = "a: 1\n\t\t\nb: 2\n" + std::string(1000, '\t');
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.strict(false);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE(result);
        REQUIRE(decoder.is_valid());
        CHECK(expected == decoder.get_result());
    }
}

TEST_CASE("toon_reader max_nesting_depth")
{
    SECTION("nested list arrays")
    {
        std::string expected = "Data item nesting exceeds limit in options at line 17";

        std::string data = "[1]:\n";
        for (std::size_t i = 1; i < 2000; ++i)
        {
            data += std::string(2*i, ' ') + "- [1]:\n";
        }
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.max_nesting_depth(16);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE_FALSE(result);
        CHECK(expected == result.error().message());
    }
    SECTION("list items at the same depth are siblings")
    {
        auto expected = jsoncons::ojson::parse(R"([[1,[2]],[3]])");

        std::string data = "[2]:\n  - [2]:\n    - 1\n    - [1]:\n      - 2\n  - [1]:\n    - 3";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.max_nesting_depth(3);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE(result);
        REQUIRE(decoder.is_valid());
        CHECK(expected == decoder.get_result());
    }
    SECTION("nested objects")
    {
        std::string expected = "Data item nesting exceeds limit in options at line 2";

        std::string data = "a:\n  b:\n    c: 1";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.max_nesting_depth(2);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE_FALSE(result);
        CHECK(expected == result.error().message());
    }
    SECTION("nested objects within limit")
    {
        auto expected = jsoncons::ojson::parse(R"({"a":{"b":{"c":1}}})");

        std::string data = "a:\n  b:\n    c: 1";
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        auto options = toon::toon_options{}.max_nesting_depth(3);
        toon::toon_string_reader reader(data, decoder, options);

        auto result = reader.try_read();
        REQUIRE(result);
        REQUIRE(decoder.is_valid());
        CHECK(expected == decoder.get_result());
    }
}

TEST_CASE("toon_reader quoted key is unescaped once")
{
    std::vector<std::pair<std::string,std::string>> cases = {
        {R"("x\\n"[2]: 1,2)", R"({"x\\n":[1,2]})"},
        {R"("a\\q"[1]: 7)", R"({"a\\q":[7]})"},
        {R"("k\\\""[1]: 7)", R"({"k\\\"":[7]})"},
        {"a: 1\n" R"("x\\n": [)", R"({"a":1,"x\\n":"["})"}
    };

    for (const auto& item : cases)
    {
        INFO(item.first);
        auto expected = jsoncons::ojson::parse(item.second);

        jsoncons::json_decoder<jsoncons::ojson> decoder;
        toon::toon_string_reader reader(item.first, decoder);

        auto result = reader.try_read();
        REQUIRE(result);
        REQUIRE(decoder.is_valid());
        CHECK(expected == decoder.get_result());
    }
}
