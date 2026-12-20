#include "fuzz_query_common.hpp"

#include <jsoncons/json.hpp>
#include <jsoncons_ext/jsonschema/jsonschema.hpp>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#if defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
namespace {

static const char* const kJsonTokens[] = {
    "{\"a\":1,\"b\":[true,false,null,\"hi\"]}",
    "{\"name\":\"alice\",\"age\":30,\"tags\":[\"x\",\"y\"]}",
    "[1,2,3,4,5]",
    "{\"nested\":{\"deep\":{\"val\":42}}}",
    "null",
    "true",
    "-9223372036854775808",
    "18446744073709551615",
};

static const char* const kSchemaTokens[] = {
    "{\"type\":\"object\",\"properties\":{\"a\":{\"type\":\"number\"}}}",
    "{\"type\":\"array\",\"items\":{\"type\":\"integer\"},\"uniqueItems\":true}",
    "{\"oneOf\":[{\"type\":\"string\"},{\"type\":\"integer\"}]}",
    "{\"anyOf\":[{\"minimum\":0},{\"maximum\":10}]}",
    "{\"allOf\":[{\"required\":[\"a\"]},{\"properties\":{\"a\":{\"const\":1}}}]}",
    "{\"if\":{\"type\":\"object\"},\"then\":{\"minProperties\":1},\"else\":{\"not\":{\"type\":\"null\"}}}",
    "{\"$defs\":{\"n\":{\"type\":\"number\"}},\"$ref\":\"#/$defs/n\"}",
    "{\"$schema\":\"https://json-schema.org/draft/2020-12/schema\",\"type\":\"object\"}",
    "{\"$schema\":\"http://json-schema.org/draft-07/schema#\",\"type\":\"object\"}",
    "{\"type\":\"string\",\"pattern\":\"^[a-z]+$\",\"minLength\":1,\"maxLength\":10}",
    "{\"type\":\"string\",\"format\":\"email\"}",
    "{\"type\":\"number\",\"multipleOf\":0.5}",
};

} // namespace
#endif // defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, std::size_t size)
{
    uint8_t opts_byte = 0;
    std::string doc_str;
    std::string schema_str;
    if (!jsoncons_fuzz::parse_input_header(data, size, opts_byte, doc_str, schema_str))
    {
        return 0;
    }

    const auto opts = jsoncons_fuzz::make_json_options(opts_byte);
    try
    {
        auto doc = jsoncons::json::parse(doc_str, opts);
        auto schema_doc = jsoncons::json::parse(schema_str, opts);
        auto schema = jsoncons::jsonschema::make_json_schema(schema_doc);

        std::size_t error_count = 0;
        schema.validate(doc, [&error_count](const jsoncons::jsonschema::validation_message&)
        {
            ++error_count;
            return jsoncons::jsonschema::walk_result::advance;
        });
        (void)error_count;
    }
    catch (const std::exception&)
    {
    }
    return 0;
}

#if defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
extern "C" std::size_t LLVMFuzzerCustomMutator(uint8_t* data,
                                               std::size_t size,
                                               std::size_t max_size,
                                               unsigned int seed)
{
    return jsoncons_fuzz::custom_mutate_delimited(
        data, size, max_size, seed,
        kJsonTokens, sizeof(kJsonTokens) / sizeof(kJsonTokens[0]),
        kSchemaTokens, sizeof(kSchemaTokens) / sizeof(kSchemaTokens[0]));
}
#endif // defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
