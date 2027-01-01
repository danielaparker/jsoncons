// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <catch/catch.hpp>
#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <iostream>

using namespace jsoncons;

TEST_CASE("json destroy tests")
{
    SECTION("array")
    {
        json j{json_array_arg};
        j.push_back(1);
        json* jptr = &j;
        for (std::size_t i = 0; i < 1000000; ++i)
        {
            json j2{json_array_arg};
            j2.push_back(1);
            jptr->push_back(j2);
            jptr = &(*jptr).back();
        }
    }
    SECTION("json")
    {
        json j{json_object_arg};
        j.insert_or_assign("one", 1);
        json* jptr = &j;
        for (std::size_t i = 0; i < 1000000; ++i)
        {
            json j2{json_object_arg};
            j2.insert_or_assign("one", 1);
            auto result = jptr->insert_or_assign("baz", j2);
            jptr = &(result.first->value());
        }
    }
    SECTION("ojson")
    {
        ojson j{json_object_arg};
        j.insert_or_assign("one", 1);
        ojson* jptr = &j;
        for (std::size_t i = 0; i < 1000000; ++i)
        {
            ojson j2{json_object_arg};
            j2.insert_or_assign("one", 1);
            auto result = jptr->insert_or_assign("baz", j2);
            jptr = &(result.first->value());
        }
    }
}
