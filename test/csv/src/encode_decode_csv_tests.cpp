// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#if defined(_MSC_VER)
#include "windows.h" // test no inadvertant macro expansions
#endif

#include <jsoncons_ext/csv/csv.hpp>

#include <jsoncons/json.hpp>
#include <jsoncons/json_reader.hpp>

#include <map>
#include <vector>
#include <catch/catch.hpp>

using namespace jsoncons;

namespace 
{
    class MyIterator
    {
        const char* p_;
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = char;
        using difference_type = std::ptrdiff_t;
        using pointer = const char*; 
        using reference = const char&;

        MyIterator(const char* p)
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

TEST_CASE("encode decode csv source")
{
    using cpp_type = std::vector<std::tuple<std::string,int>>;
    std::string input = "\"a\",1\n\"b\",2";
    auto options = csv::csv_options{}
        .mapping_kind(csv::csv_mapping_kind::n_rows)
        .assume_header(false);

    SECTION("from string")
    {
        cpp_type v = csv::decode_csv<cpp_type>(input, options);
        REQUIRE(2 == v.size()); //-V521
        CHECK(std::get<0>(v[0]) == "a"); //-V521
        CHECK(1 == std::get<1>(v[0])); //-V521
        CHECK(std::get<0>(v[1]) == "b"); //-V521
        CHECK(2 == std::get<1>(v[1])); //-V521

        std::string s2;
        csv::encode_csv(v, s2, options);

        jsoncons::json j1 = csv::decode_csv<jsoncons::json>(input);
        jsoncons::json j2 = csv::decode_csv<jsoncons::json>(s2);

        CHECK(j2 == j1); //-V521

        jsoncons::json j3 = csv::decode_csv<jsoncons::json>(s2.begin(), s2.end());
        CHECK(j3 == j1); //-V521
    }

    SECTION("from stream")
    {
        std::stringstream is(input);
        cpp_type v = csv::decode_csv<cpp_type>(is, options);
        REQUIRE(2 == v.size()); //-V521
        CHECK(std::get<0>(v[0]) == "a"); //-V521
        CHECK(1 == std::get<1>(v[0])); //-V521
        CHECK(std::get<0>(v[1]) == "b"); //-V521
        CHECK(2 == std::get<1>(v[1])); //-V521

        std::stringstream ss2;
        csv::encode_csv(v, ss2, options);

        jsoncons::json j1 = csv::decode_csv<jsoncons::json>(input);

        jsoncons::json j2 = csv::decode_csv<jsoncons::json>(ss2);
        CHECK(j2 == j1); //-V521
    }

    SECTION("from iterator")
    {
        cpp_type v = csv::decode_csv<cpp_type>(input.begin(), input.end(), options);
        REQUIRE(2 == v.size()); //-V521
        CHECK(std::get<0>(v[0]) == "a"); //-V521
        CHECK(1 == std::get<1>(v[0])); //-V521
        CHECK(std::get<0>(v[1]) == "b"); //-V521
        CHECK(2 == std::get<1>(v[1])); //-V521

        std::stringstream ss2;
        csv::encode_csv(v, ss2, options);

        jsoncons::json j1 = csv::decode_csv<jsoncons::json>(input);
        jsoncons::json j2 = csv::decode_csv<jsoncons::json>(ss2);

        CHECK(j2 == j1); //-V521
    }

    SECTION("from custom iterator")
    {
        MyIterator it(input.data());
        MyIterator end(input.data() + input.length());

        cpp_type v = csv::decode_csv<cpp_type>(it, end, options);
        REQUIRE(2 == v.size()); //-V521
        CHECK(std::get<0>(v[0]) == "a"); //-V521
        CHECK(1 == std::get<1>(v[0])); //-V521
        CHECK(std::get<0>(v[1]) == "b"); //-V521
        CHECK(2 == std::get<1>(v[1])); //-V521

        std::stringstream ss2;
        csv::encode_csv(v, ss2, options);

        jsoncons::json j1 = csv::decode_csv<jsoncons::json>(input);
        jsoncons::json j2 = csv::decode_csv<jsoncons::json>(ss2);

        CHECK(j2 == j1); //-V521
    }
}

TEST_CASE("encode_csv quotes column names that contain a delimiter or quote")
{
    auto j = json::parse(R"([{"a,b":"x","c\"d":"y","e":"z"}])");
    auto options = csv::csv_options{}
        .assume_header(true)
        .mapping_kind(csv::csv_mapping_kind::n_objects);

    std::string output;
    csv::encode_csv(j, output, options);
    CHECK("\"a,b\",\"c\"\"d\",e\nx,y,z\n" == output);
    CHECK(j == csv::decode_csv<json>(output, options));
}

TEST_CASE("encode_csv quotes fields that contain the subfield delimiter")
{
    auto options = csv::csv_options{}
        .assume_header(true)
        .mapping_kind(csv::csv_mapping_kind::n_objects)
        .subfield_delimiter(';');

    SECTION("value")
    {
        auto j = json::parse(R"([{"a":["x;y","z"],"b":"w"}])");

        std::string output;
        csv::encode_csv(j, output, options);
        CHECK("a,b\n\"x;y\";z,w\n" == output);
        CHECK(j == csv::decode_csv<json>(output, options));
    }

    SECTION("column name")
    {
        auto j = json::parse(R"([{"a;b":"x","c":"y"}])");

        std::string output;
        csv::encode_csv(j, output, options);
        CHECK("\"a;b\",c\nx,y\n" == output);
        CHECK(j == csv::decode_csv<json>(output, options));
    }
}

TEST_CASE("decode_csv non-numeric string into double reports error")
{
    // Regression test for as_double silently returning 0.0
    // when a string_value event is decoded into a floating-point type.
    // Introduced in caacd258a ("Remove chars_to, replace with to_double"):
    // the new to_double API's return code was not propagated to ec, so
    // non-numeric and empty cells were coerced to 0.0 without error.
    using cpp_type = std::vector<std::vector<double>>;
    auto options = csv::csv_options{}
        .mapping_kind(csv::csv_mapping_kind::n_rows)
        .assume_header(false);

    SECTION("non-numeric token")
    {
        std::string s = "hey\n";
        auto result = csv::try_decode_csv<cpp_type>(s, options);
        REQUIRE(!result); //-V521
        REQUIRE_THROWS(csv::decode_csv<cpp_type>(s, options));
    }

    SECTION("empty trailing field")
    {
        std::string s = "0,\n";
        auto result = csv::try_decode_csv<cpp_type>(s, options);
        REQUIRE(!result); //-V521
        REQUIRE_THROWS(csv::decode_csv<cpp_type>(s, options));
    }
}

TEST_CASE("encode_csv quotes values that contain a line break")
{
    auto j = json::parse(R"([{"a":"line1\nline2","b":"cr\rhere"}])");
    auto options = csv::csv_options{}
        .assume_header(true)
        .mapping_kind(csv::csv_mapping_kind::n_objects);

    std::string output;
    csv::encode_csv(j, output, options);
    CHECK("a,b\n\"line1\nline2\",\"cr\rhere\"\n" == output);
    CHECK(j == csv::decode_csv<json>(output, options));
}


namespace
{

struct csv_string_encoder_reset_test_fixture
{
    std::string output1;
    std::string output2;
    csv::csv_string_encoder encoder;

    csv_string_encoder_reset_test_fixture()
        : encoder(output1, csv::csv_options().assume_header(true))
    {}

    std::string string1() const {return output1;}
    std::string string2() const {return output2;}
};

struct csv_stream_encoder_reset_test_fixture
{
    std::ostringstream output1;
    std::ostringstream output2;
    csv::csv_stream_encoder encoder;

    csv_stream_encoder_reset_test_fixture()
        : encoder(output1, csv::csv_options().assume_header(true))
    {}

    std::string string1() const {return output1.str();}
    std::string string2() const {return output2.str();}
};

} // namespace

TEMPLATE_TEST_CASE("test_csv_encoder_reset", "",
                   csv_string_encoder_reset_test_fixture,
                   csv_stream_encoder_reset_test_fixture)
{
    using fixture_type = TestType;
    fixture_type f;

    // Parially encode, reset, then fully encode to same sink
    f.encoder.begin_array();
        f.encoder.begin_array();
            f.encoder.string_value("h1");
            f.encoder.string_value("h2");
        f.encoder.end_array();
        f.encoder.begin_array();
            f.encoder.uint64_value(1);
        // Missing column and array end
    f.encoder.flush();

    CHECK("h1,h2\n1" == f.string1()); // streaming case
    f.encoder.reset();
    f.encoder.begin_array();
        f.encoder.begin_array();
            f.encoder.string_value("h3");
            f.encoder.string_value("h4");
        f.encoder.end_array();
        f.encoder.begin_array();
            f.encoder.uint64_value(3);
            f.encoder.uint64_value(4);
        f.encoder.end_array();
    f.encoder.end_array();
    f.encoder.flush();
    CHECK("h1,h2\n1h3,h4\n3,4\n" == f.string1()); // streaming case

    // Reset and encode to different sink
    f.encoder.reset(f.output2);
    f.encoder.begin_array();
        f.encoder.begin_array();
            f.encoder.string_value("h5");
            f.encoder.string_value("h6");
        f.encoder.end_array();
        f.encoder.begin_array();
            f.encoder.uint64_value(5);
            f.encoder.uint64_value(6);
        f.encoder.end_array();
    f.encoder.end_array();
    f.encoder.flush();
    CHECK("h5,h6\n5,6\n" == f.string2());
}

namespace { namespace ns {

    struct Person
    {
        std::string name;
    };

}}

JSONCONS_ALL_MEMBER_TRAITS(ns::Person, name)

#if defined(JSONCONS_HAS_STATEFUL_ALLOCATOR) && JSONCONS_HAS_STATEFUL_ALLOCATOR == 1

#include <scoped_allocator>
#include <common/mock_stateful_allocator.hpp>

template <typename T>
using MyScopedAllocator = std::scoped_allocator_adaptor<mock_stateful_allocator<T>>;

TEST_CASE("encode_csv allocator_set overloads")
{
    MyScopedAllocator<char> temp_alloc(1);

    //auto aset = make_alloc_set(jsoncons::temp_alloc_arg, temp_alloc);

    jsoncons::json persons(jsoncons::json_array_arg);

    jsoncons::json person(jsoncons::json_object_arg);
    person.try_emplace("name", "John Smith");

    persons.emplace_back(std::move(person));

    SECTION("json, stream")
    {
        std::string s;
        std::stringstream ss(s);

        auto options = jsoncons::csv::csv_options{}
            .assume_header(true);
        options.mapping_kind(jsoncons::csv::csv_mapping_kind::n_objects);
        csv::encode_csv(/*aset,*/ persons, ss, options);
        jsoncons::json other = csv::decode_csv<jsoncons::json>(/*aset,*/ ss, options);
        CHECK(other == persons);
    }
    SECTION("custom, stream")
    {
        std::string s;
        std::stringstream ss(s);
        auto options = jsoncons::csv::csv_options{}
            .assume_header(true);
        options.mapping_kind(jsoncons::csv::csv_mapping_kind::n_objects);
        csv::encode_csv(/*aset,*/ persons, ss, options);
        auto other = csv::decode_csv<std::vector<ns::Person>>(/*aset,*/ ss, options);
        REQUIRE(1 == other.size());
        CHECK(other[0].name == persons[0].at("name").as_string());
    }
}

#endif

TEST_CASE("csv quote_escape_char that differs from quote_char")
{
    auto options = csv::csv_options{}
        .quote_escape_char('\\');

    SECTION("escape character inside quotes")
    {
        auto j = jsoncons::ojson::parse(R"([["a\\","\\","\\\\"],["C:\\new, old","x\\\"y","\"\\"]])");
        std::string expected = R"("a\\","\\","\\\\"
"C:\\new, old","x\\\"y","\"\\"
)";

        for (auto style : {csv::quote_style_kind::all, csv::quote_style_kind::nonnumeric})
        {
            auto write_options = csv::csv_options{options}.quote_style(style);
            std::string buf;
            csv::encode_csv(j, buf, write_options);
            CHECK(buf == expected);
            CHECK(csv::decode_csv<jsoncons::ojson>(buf, options) == j);
        }
    }

    SECTION("unquoted values keep the escape character as it is")
    {
        auto j = jsoncons::ojson::parse(R"([["a\\b","\\","x\\,y"]])");
        std::string buf;
        csv::encode_csv(j, buf, options);
        CHECK(buf == "a\\b,\\,\"x\\\\,y\"\n");
        CHECK(csv::decode_csv<jsoncons::ojson>(buf, options) == j);
    }

    SECTION("column names")
    {
        auto j = jsoncons::ojson::parse(R"([{"a,\\":1,"\\\"b":2,"c\\d":3}])");
        std::string buf;
        csv::encode_csv(j, buf, options);
        CHECK(buf == "\"a,\\\\\",\"\\\\\\\"b\",c\\d\n1,2,3\n");
        auto read_options = csv::csv_options{options}.assume_header(true);
        CHECK(csv::decode_csv<jsoncons::ojson>(buf, read_options) == j);
    }

    SECTION("other characters after the escape character are still an error")
    {
        std::string data = "\"a\\b\"\n";
        std::error_code ec;
        jsoncons::json_decoder<jsoncons::ojson> decoder;
        csv::csv_string_reader reader(data, decoder, options);
        reader.read(ec);
        CHECK(ec == csv::csv_errc::invalid_escaped_char);
    }
}
