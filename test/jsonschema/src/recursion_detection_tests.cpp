// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#include <jsoncons_ext/jsonschema/jsonschema.hpp>
#include <jsoncons_ext/jsonpatch/jsonpatch.hpp>
#include <jsoncons/json.hpp>
#include <jsoncons/utility/byte_string.hpp>

#include <fstream>
#include <iostream>
#include <regex>
#include <catch/catch.hpp>

using jsoncons::json;
namespace jsonschema = jsoncons::jsonschema;
namespace jsonpatch = jsoncons::jsonpatch;

TEST_CASE("jsonschema recursion detection tests")
{
    SECTION("test 1")
    {
        auto schema = jsonschema::make_json_schema(json::parse(R"({"$ref": "#"})"));
        int errors = 0;
        REQUIRE_THROWS(schema.validate(json::parse(R"(1)"), [&](const jsonschema::validation_message& m) {
            ++errors;
            std::cout << "error at \"" << m.instance_location().to_string() << "\" (eval path \""
                << m.eval_path().to_string() << "\"): " << m.message() << "\n";
            return jsonschema::walk_state::advance;
            }));
    }
}

