#include "fuzz_query_common.hpp"

#include <jsoncons/json.hpp>
#include <jsoncons_ext/jsonpath/jsonpath.hpp>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#if defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
namespace {

static const char* const kJsonTokens[] = {
    "{\"a\":1,\"b\":[true,false,null,\"hi\"]}",
    "[{\"n\":-9223372036854775808,\"d\":0},{\"n\":9223372036854775807,\"d\":-1}]",
    "[{\"n\":18446744073709551615,\"d\":0}]",
    "{\"nested\":{\"deep\":{\"val\":42}}}",
    "{\"a\": /* comment */ 1,}",
    "[1,2,3,4,5]",
    "null",
    "\"hello\"",
};

static const char* const kJsonPathTokens[] = {
    "$.nested.deep.val",
    "$[*].n",
    "$..*",
    "$[?(-@.n > 9e18)].n",
    "$[?(@.n / @.d > 0)].n",
    "$[?(@.n % @.d == 0)].n",
    "$[?(@.n + @.d > 0)].n",
    "$[?(@.n - @.d < 0)].n",
    "$[?(@.n * @.d > 0)].n",
    "$[?(@.a =~ /hi/)]",
    "$[0:5:2]",
    "$.a[?length(@) > 0]",
    "$.a[?match(@, '.*')]",
    "sum($[*])",
    "keys($)",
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
        auto expr = jsoncons::jsonpath::make_expression<jsoncons::json>(expr_str, ec);
        if (!ec)
        {
            auto result = expr.evaluate(doc);
            std::string dumped;
            result.dump(dumped);
            (void)dumped;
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
        kJsonPathTokens, sizeof(kJsonPathTokens) / sizeof(kJsonPathTokens[0]));
}
#endif // defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
