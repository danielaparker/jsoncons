#include "fuzz_query_common.hpp"

#include <jsoncons/json.hpp>
#include <jsoncons_ext/jmespath/jmespath.hpp>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#if defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
namespace {

static const char* const kJsonTokens[] = {
    "{\"a\":1,\"b\":[true,false,null,\"hi\"]}",
    "[{\"name\":\"x\",\"price\":9.99},{\"name\":\"y\",\"price\":19.5}]",
    "{\"nested\":{\"deep\":{\"val\":42}}}",
    "{\"a\": /* comment */ 1,}",
    "[1,2,3,4,5]",
    "{\"people\":[{\"age\":20,\"name\":\"a\"},{\"age\":30,\"name\":\"b\"}]}",
    "null",
    "{}",
};

static const char* const kJmesPathTokens[] = {
    "b[0]",
    "items[*].name",
    "length(@)",
    "sort_by(@, &price)",
    "people[?age > `20`].name",
    "{a: a, b: b[0]}",
    "[a, b]",
    "(a | @)",
    "keys(@)",
    "values(@)",
    "min_by(@, &price)",
    "max_by(@, &price)",
    "foo)",
    "fn(a, b",
    "{?",
    "[?",
    "let $x = a in $x",
    "`-9223372036854775808`",
};

} // namespace
#endif // defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, std::size_t size)
{
    uint8_t opts_byte = 0;
    std::string doc_str;
    std::string expr_str;
    if (!jsoncons_fuzz::parse_input_header(data, size, opts_byte, doc_str, expr_str))
    {
        return 0;
    }

    const auto opts = jsoncons_fuzz::make_json_options(opts_byte);
    try
    {
        auto doc = jsoncons::json::parse(doc_str, opts);
        std::error_code ec;
        auto expr = jsoncons::jmespath::make_expression<jsoncons::json>(expr_str, ec);
        if (!ec)
        {
            auto result = expr.evaluate(doc, ec);
            if (!ec)
            {
                std::string dumped;
                result.dump(dumped);
                (void)dumped;
            }
        }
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
        kJmesPathTokens, sizeof(kJmesPathTokens) / sizeof(kJmesPathTokens[0]));
}
#endif // defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
