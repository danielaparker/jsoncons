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
        json* jptr = &j;
        for (std::size_t i = 0; i < 1000000; ++i)
        {
            json j2{json_array_arg};
            jptr->push_back(j2);
            jptr = &((*jptr)[0]);
        }
    }
}
