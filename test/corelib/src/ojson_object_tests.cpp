// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <jsoncons/json_encoder.hpp>
#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <map>
#include <iterator>
#include <catch/catch.hpp>

using namespace jsoncons;

TEST_CASE("ojson insert(first,last) test")
{
    SECTION("copy map into ojson")
    {
        std::map<std::string,double> m1 = {{"f",4},{"e",5},{"d",6}};
        std::map<std::string,double> m2 = {{"c",1},{"b",2},{"a",3}};

        jsoncons::ojson doc;
        doc.insert(m1.begin(),m1.end());
        doc.insert(m2.begin(),m2.end());

        //std::cout << doc << "\n";

        REQUIRE(6 == doc.size());
        auto it = doc.object_range().begin();
        CHECK(it++->key() == "d");
        CHECK(it++->key() == "e");
        CHECK(it++->key() == "f");
        CHECK(it++->key() == "a");
        CHECK(it++->key() == "b");
        CHECK(it++->key() == "c");
    }
    SECTION("copy map into ojson with duplicates")
    {
        std::map<std::string, double> m1 = {{"f", 4}, {"e", 5}, {"d", 6}, {"e", 7}};
        std::map<std::string, double> m2 = {{"c", 1}, {"b", 2}, {"a", 3}, {"b", 3}, {"e", 5}};

        jsoncons::ojson doc;
        doc.insert(m1.begin(), m1.end());
        doc.insert(m2.begin(), m2.end());

        //std::cout << doc << "\n";

        REQUIRE(6 == doc.size());
        auto it = doc.object_range().begin();
        CHECK(it++->key() == "d");
        CHECK(it++->key() == "e");
        CHECK(it++->key() == "f");
        CHECK(it++->key() == "a");
        CHECK(it++->key() == "b");
        CHECK(it++->key() == "c");
    }
}

TEST_CASE("ojson parse_duplicate_names")
{
    SECTION("duplicates at front")
    {
        jsoncons::ojson doc = jsoncons::ojson::parse(R"({"first":1,"first":2,"second":2,"third":3})");
        REQUIRE(3 == doc.size());
        CHECK(1 == doc["first"].as<int>());
        CHECK(2 == doc["second"].as<int>());
        CHECK(3 == doc["third"].as<int>());
    }

    SECTION("duplicates at back")
    {
        jsoncons::ojson doc = jsoncons::ojson::parse(R"({"first":1,"second":2,"third":3,"third":4})");
        REQUIRE(3 == doc.size());
        CHECK(1 == doc["first"].as<int>());
        CHECK(2 == doc["second"].as<int>());
        CHECK(3 == doc["third"].as<int>());
    }

    SECTION("duplicates at endpoints")
    {
        jsoncons::ojson doc = jsoncons::ojson::parse(R"({"first":1,"second":2,"third":3,"first":4})");
        REQUIRE(3 == doc.size());
        CHECK(1 == doc["first"].as<int>());
        CHECK(2 == doc["second"].as<int>());
        CHECK(3 == doc["third"].as<int>());
    }

    SECTION("510 duplicate char keys")
    {
        jsoncons::ojson expected{jsoncons::json_object_arg};
        expected["foo"] = 0;
        expected["baz"] = 256;

        std::string str = "{";
        for (std::size_t i = 0; i < 256; ++i)
        {
            if (i > 0)
            {
                str.push_back(',');
            }
            str.append(R"("foo":)");
            str.append(std::to_string(i));
        }
        for (std::size_t i = 256; i < 512; ++i)
        {
            str.push_back(',');
            str.append(R"("baz":)");
            str.append(std::to_string(i));
        }
        str.push_back('}');

        auto j = jsoncons::ojson::parse(str);
        CHECK(expected == j);
    }

    SECTION("1022 duplicate char keys")
    {
        jsoncons::ojson expected{jsoncons::json_object_arg};
        expected["foo"] = 0;
        expected["baz"] = 512;

        std::string str = "{";
        for (std::size_t i = 0; i < 512; ++i)
        {
            if (i > 0)
            {
                str.push_back(',');
            }
            str.append(R"("foo":)");
            str.append(std::to_string(i));
        }
        for (std::size_t i = 512; i < 1024; ++i)
        {
            str.push_back(',');
            str.append(R"("baz":)");
            str.append(std::to_string(i));
        }
        str.push_back('}');

        auto j = jsoncons::ojson::parse(str);
        CHECK(expected == j);
    }

    SECTION("510 duplicate wchar_t keys")
    {
        jsoncons::wojson expected{jsoncons::json_object_arg};
        expected[L"foo"] = 0;
        expected[L"baz"] = 256;

        std::wstring str = L"{";
        for (std::size_t i = 0; i < 256; ++i)
        {
            if (i > 0)
            {
                str.push_back(',');
            }
            str.append(LR"("foo":)");
            str.append(std::to_wstring(i));
        }
        for (std::size_t i = 256; i < 512; ++i)
        {
            str.push_back(',');
            str.append(LR"("baz":)");
            str.append(std::to_wstring(i));
        }
        str.push_back('}');

        auto j = wojson::parse(str);
        CHECK(expected == j);
    }
}

TEST_CASE("ojson object erase with iterator")
{
    SECTION("ojson erase with iterator")
    {
        jsoncons::ojson doc(jsoncons::json_object_arg);

        doc.try_emplace("a", 1);
        doc.try_emplace("b", 2);
        doc.try_emplace("c", 3);

        auto it = doc.object_range().begin();
        while (it != doc.object_range().end())
        {
            if (it->key() == "a" || it->key() == "c")
            {
                it = doc.erase(it);
            }
            else
            {
                it++;
            }
        }

        CHECK(1 == doc.size());
        CHECK(2 == doc.at("b"));
        CHECK(doc.at("b") == 2.0);
        CHECK(doc.at("b") == 2.0f);
        CHECK(2 == doc["b"]);
    }

    SECTION("ojson erase with iterator 2")
    {
        jsoncons::ojson doc(jsoncons::json_object_arg);

        doc.try_emplace("a", 1);
        doc.try_emplace("b", 2);
        doc.try_emplace("c", 3);

        auto it = doc.object_range().begin();
        while (it != doc.object_range().end())
        {
            if (it->key() == "a")
            {
                it = doc.erase(it, it+2);
            }
            else
            {
                it++;
            }
        }

        CHECK(1 == doc.size());
        CHECK(3 == doc.at("c"));
        CHECK(3 == doc["c"]);
    }

    SECTION("ojson erase with iterator 3")
    {
        jsoncons::ojson doc(jsoncons::json_object_arg);

        doc.try_emplace("c", 1);
        doc.try_emplace("b", 2);
        doc.try_emplace("a", 3);

        auto it = doc.object_range().begin();
        while (it != doc.object_range().end())
        {
            if (it->key() == "c")
            {
                it = doc.erase(it, it+2);
            }
            else
            {
                it++;
            }
        }

        CHECK(1 == doc.size());
        CHECK(3 == doc.at("a"));
        CHECK(3 == doc["a"]);
    }
}


TEST_CASE("test_ojson_merge")
{
    jsoncons::ojson doc = jsoncons::ojson::parse(R"(
    {
        "a" : 1,
        "b" : 2
    }
    )");

    const ojson source = jsoncons::ojson::parse(R"(
    {
        "a" : 2,
        "c" : 3,
        "d" : 4,
        "b" : 5,
        "e" : 6
    }
    )");

    SECTION("merge doc with source")
    {
        const ojson expected = jsoncons::ojson::parse(R"(
        {
            "a" : 1,
            "b" : 2,
            "c" : 3,
            "d" : 4,
            "e" : 6
        }
        )");
        doc.merge(source);
        CHECK(expected == doc);
    }

    SECTION("merge doc")
    {
        const ojson expected = jsoncons::ojson::parse(R"(
{"a":1,"b":2,"c":3,"d":4,"e":6}
        )");
        doc.merge(doc.object_range().begin()+1,source);
        CHECK(expected == doc);
    }

    //std::cout << doc << '\n';
}

TEST_CASE("test_ojson_merge_move")
{
    jsoncons::ojson doc = jsoncons::ojson::parse(R"(
    {
        "a" : "1",
        "d" : [1,2,3]
    }
    )");

    jsoncons::ojson source = jsoncons::ojson::parse(R"(
    {
        "a" : "2",
        "c" : [4,5,6]
    }
    )");

    SECTION("merge source into doc")
    {
        jsoncons::ojson expected = jsoncons::ojson::parse(R"(
        {
            "a" : "1",
            "d" : [1,2,3],
            "c" : [4,5,6]
        }
        )");

        doc.merge(std::move(source));
        CHECK(expected == doc);
    }
    SECTION("merge source into doc at begin")
    {
        jsoncons::ojson expected = jsoncons::ojson::parse(R"(
        {
            "a" : "1",
            "d" : [1,2,3],
            "c" : [4,5,6]
        }
        )");

        doc.merge(doc.object_range().begin(),std::move(source));
        CHECK(expected == doc);
    }


    //std::cout << "(1)\n" << doc << '\n';
    //std::cout << "(2)\n" << source << '\n';
}

TEST_CASE("ojson merge_or_update test")
{
    jsoncons::ojson doc = jsoncons::ojson::parse(R"(
    {
        "a" : 1,
        "b" : 2
    }
    )");

    const ojson source = jsoncons::ojson::parse(R"(
    {
        "a" : 2,
        "c" : 3
    }
    )");

    SECTION("merge_or_update source into doc")
    {
        const ojson expected = jsoncons::ojson::parse(R"(
        {
            "a" : 2,
            "b" : 2,
            "c" : 3
        }
        )");
        doc.merge_or_update(source);
        CHECK(expected == doc);
    }

    SECTION("merge_or_update source into doc at pos 1")
    {
        const ojson expected = jsoncons::ojson::parse(R"(
        {
            "a" : 2,
            "b" : 2,
            "c" : 3
        }
        )");
        doc.merge_or_update(doc.object_range().begin()+1,source);
        CHECK(expected == doc);
    }

    //std::cout << doc << '\n';
}

TEST_CASE("test_ojson_merge_or_update_move")
{
    jsoncons::ojson doc = jsoncons::ojson::parse(R"(
    {
        "a" : "1",
        "d" : [1,2,3]
    }
    )");

    jsoncons::ojson source = jsoncons::ojson::parse(R"(
    {
        "a" : "2",
        "c" : [4,5,6]
    }
    )");

    SECTION("merge or update doc from source")
    {
        jsoncons::ojson expected = jsoncons::ojson::parse(R"(
        {
            "a" : "2",
            "d" : [1,2,3],
            "c" : [4,5,6]
        }
        )");

        doc.merge_or_update(std::move(source));
        //CHECK(expected == doc);
    }
    SECTION("merge or update doc from source at pos")
    {
        jsoncons::ojson expected = jsoncons::ojson::parse(R"(
        {
            "a" : "2",
            "d" : [1,2,3],
            "c" : [4,5,6]
        }
        )");

        doc.merge_or_update(doc.object_range().begin(),std::move(source));
        CHECK(expected == doc);
    }
}

TEST_CASE("ojson large object construction test")
{
    // A large object with duplicate keys interleaved: the first
    // occurrence wins and insertion order is preserved.
    std::ostringstream ss;
    ss << "{";
    for (int i = 0; i < 5000; ++i)
    {
        if (i) ss << ",";
        ss << "\"k" << (i % 2000) << "\":" << i;
    }
    ss << "}";
    ojson doc = ojson::parse(ss.str());
    REQUIRE(2000 == doc.size());
    CHECK(doc["k0"].as<int>() == 0);
    CHECK(doc["k1999"].as<int>() == 1999);
    CHECK(doc.object_range().begin()->key() == "k0");

    // Range insert into a large object keeps existing members and
    // appends only new keys, in order.
    std::vector<std::pair<std::string,int>> extra;
    for (int i = 1500; i < 3500; ++i)
    {
        extra.emplace_back("k" + std::to_string(i), i);
    }
    doc.insert(extra.begin(), extra.end());
    REQUIRE(3500 == doc.size());
    CHECK(doc["k1500"].as<int>() == 1500);
    CHECK(doc["k3499"].as<int>() == 3499);
}

#if defined(JSONCONS_HAS_STATEFUL_ALLOCATOR) && JSONCONS_HAS_STATEFUL_ALLOCATOR == 1

#include <common/mock_stateful_allocator.hpp>
#include <scoped_allocator>

template <typename T>
using MyScopedAllocator = std::scoped_allocator_adaptor<mock_stateful_allocator<T>>;

using cust_json = jsoncons::basic_json<char, jsoncons::ordered_policy, MyScopedAllocator<char>>;

TEST_CASE("cust_json.merge test with ordered_policy and statefule allocator")
{
    MyScopedAllocator<char> alloc(1);

    cust_json doc = cust_json::parse(make_alloc_set(alloc), R"(
    {
        "a" : 1,
        "b" : 2
    }
    )");

    const cust_json source = cust_json::parse(make_alloc_set(alloc), R"(
    {
        "a" : 2,
        "c" : 3,
        "d" : 4,
        "b" : 5,
        "e" : 6
    }
    )");

    SECTION("merge doc with source")
    {
        const cust_json expected = cust_json::parse(make_alloc_set(alloc), R"(
        {
            "a" : 1,
            "b" : 2,
            "c" : 3,
            "d" : 4,
            "e" : 6
        }
        )");
        doc.merge(source);
        CHECK(expected == doc);
    }

    SECTION("merge doc")
    {
        const cust_json expected = cust_json::parse(make_alloc_set(alloc), R"(
{"a":1,"b":2,"c":3,"d":4,"e":6}
        )");
        doc.merge(doc.object_range().begin()+1,source);
        CHECK(expected == doc);
    }

}

TEST_CASE("cust_json object erase with iterator")
{
    MyScopedAllocator<char> alloc(1);

    SECTION("cust_json erase with iterator")
    {
        cust_json doc(jsoncons::json_object_arg, alloc);

        doc.try_emplace("a", 1);
        doc.try_emplace("b", 2);
        doc.try_emplace("c", 3);

        auto it = doc.object_range().begin();
        while (it != doc.object_range().end())
        {
            if (it->key() == jsoncons::string_view("a") || it->key() == jsoncons::string_view("c"))
            {
                it = doc.erase(it);
            }
            else
            {
                it++;
            }
        }

        CHECK(1 == doc.size());
        CHECK(2 == doc.at("b"));
        CHECK(2 == doc["b"]);
    }

    SECTION("cust_json erase with iterator 2")
    {
        cust_json doc(jsoncons::json_object_arg, alloc);

        doc.try_emplace("a", 1);
        doc.try_emplace("b", 2);
        doc.try_emplace("c", 3);

        auto it = doc.object_range().begin();
        while (it != doc.object_range().end())
        {
            if (it->key() == jsoncons::string_view("a"))
            {
                it = doc.erase(it, it+2);
            }
            else
            {
                it++;
            }
        }

        CHECK(1 == doc.size());
        CHECK(3 == doc.at("c"));
        CHECK(3 == doc["c"]);
    }

    SECTION("cust_json erase with iterator 3")
    {
        cust_json doc(jsoncons::json_object_arg, alloc);

        doc.try_emplace("c", 1);
        doc.try_emplace("b", 2);
        doc.try_emplace("a", 3);

        auto it = doc.object_range().begin();
        while (it != doc.object_range().end())
        {
            if (it->key() == jsoncons::string_view("c"))
            {
                it = doc.erase(it, it+2);
            }
            else
            {
                it++;
            }
        }

        CHECK(1 == doc.size());
        CHECK(3 == doc.at("a"));
        CHECK(3 == doc["a"]);
    }
}

TEST_CASE("cust_json merge_or_update test")
{
    MyScopedAllocator<char> alloc(1);

    cust_json doc = cust_json::parse(make_alloc_set(alloc), R"(
    {
        "a" : 1,
        "b" : 2
    }
    )");

    const cust_json source = cust_json::parse(make_alloc_set(alloc), R"(
    {
        "a" : 2,
        "c" : 3
    }
    )");

    SECTION("merge_or_update source into doc")
    {
        const cust_json expected = cust_json::parse(make_alloc_set(alloc), R"(
        {
            "a" : 2,
            "b" : 2,
            "c" : 3
        }
        )");
        doc.merge_or_update(source);
        CHECK(expected == doc);
    }

    SECTION("merge_or_update source into doc at pos 1")
    {
        const cust_json expected = cust_json::parse(make_alloc_set(alloc), R"(
        {
            "a" : 2,
            "b" : 2,
            "c" : 3
        }
        )");
        doc.merge_or_update(doc.object_range().begin()+1,source);
        CHECK(expected == doc);
    }
}

#endif
