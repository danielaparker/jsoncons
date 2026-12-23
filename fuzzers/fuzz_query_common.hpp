#ifndef JSONCONS_FUZZ_QUERY_COMMON_HPP
#define JSONCONS_FUZZ_QUERY_COMMON_HPP

#include <jsoncons/json.hpp>
#include <jsoncons/json_options.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#if defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
#include <algorithm>
#include <random>

extern "C" std::size_t LLVMFuzzerMutate(uint8_t* data, std::size_t size, std::size_t max_size);
#endif

namespace jsoncons_fuzz {

static constexpr std::size_t kHeaderBytes = 1;
static constexpr std::size_t kMaxFuzzInputSize = 64u * 1024u;
#if defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
static constexpr unsigned int kRawMutationPercent = 15u;
#endif

inline bool parse_input_header(const uint8_t* data, std::size_t size,
                               uint8_t& opts_byte,
                               std::string& part1,
                               std::string& part2,
                               char delim = '\0')
{
    if (data == nullptr || size <= kHeaderBytes || size > kMaxFuzzInputSize)
    {
        return false;
    }

    opts_byte = data[0];
    const char* rest = reinterpret_cast<const char*>(data + kHeaderBytes);
    const std::size_t rest_len = size - kHeaderBytes;
    const void* sep = std::memchr(rest, static_cast<unsigned char>(delim), rest_len);
    if (sep == nullptr)
    {
        part1.assign(rest, rest_len);
        part2.clear();
    }
    else
    {
        const std::size_t split = static_cast<std::size_t>(static_cast<const char*>(sep) - rest);
        part1.assign(rest, split);
        part2.assign(rest + split + 1, rest_len - split - 1);
    }
    return true;
}

inline jsoncons::json_options make_json_options(uint8_t opts_byte)
{
    jsoncons::json_options opts;
    opts.allow_comments((opts_byte & 0x01u) != 0u);
    opts.allow_trailing_comma((opts_byte & 0x02u) != 0u);
    opts.lossless_number((opts_byte & 0x04u) != 0u);
    opts.lossless_bignum((opts_byte & 0x08u) != 0u);
    opts.max_nesting_depth(16 + static_cast<int>((opts_byte >> 4) * 8));
    return opts;
}

#if defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)
// Optional libFuzzer custom mutator helpers. Enable with
// -DJSONCONS_FUZZ_USE_CUSTOM_MUTATOR when linking against libFuzzer; disabled
// by default so targets remain compatible with other fuzzing engines.
inline void inject_token(std::minstd_rand& rng,
                         std::string& target,
                         const char* const* tokens,
                         std::size_t token_count,
                         std::size_t max_len)
{
    if (token_count == 0 || max_len == 0)
    {
        return;
    }
    const char* raw = tokens[rng() % token_count];
    const std::size_t tok_len = std::strlen(raw);
    if (tok_len == 0 || target.size() + tok_len > max_len)
    {
        return;
    }
    const std::size_t pos = target.empty() ? 0 : (rng() % (target.size() + 1));
    target.insert(pos, raw, tok_len);
}

inline void mutate_component(std::minstd_rand& rng,
                             std::string& comp,
                             std::size_t max_len,
                             const char* const* tokens,
                             std::size_t token_count)
{
    if (max_len == 0)
    {
        return;
    }
    const unsigned int action = rng() % 4u;
    if (action == 0u && token_count > 0)
    {
        inject_token(rng, comp, tokens, token_count, max_len);
        return;
    }
    if (action == 1u && token_count > 0)
    {
        const char* raw = tokens[rng() % token_count];
        const std::size_t tok_len = std::strlen(raw);
        if (tok_len <= max_len)
        {
            comp.assign(raw, tok_len);
            return;
        }
    }
    const std::size_t cap = std::min(max_len, std::max<std::size_t>(comp.size() + 64u, 64u));
    const std::size_t orig = std::min(comp.size(), cap);
    comp.resize(cap);
    const std::size_t new_len =
        LLVMFuzzerMutate(reinterpret_cast<uint8_t*>(&comp[0]), orig, cap);
    comp.resize(std::min(new_len, cap));
}

inline std::size_t custom_mutate_delimited(uint8_t* data,
                                           std::size_t size,
                                           std::size_t max_size,
                                           unsigned int seed,
                                           const char* const* primary_tokens,
                                           std::size_t primary_count,
                                           const char* const* secondary_tokens,
                                           std::size_t secondary_count,
                                           char delim = '\0')
{
    if (data == nullptr || max_size == 0)
    {
        return 0;
    }
    std::minstd_rand rng(seed);
    if (size <= kHeaderBytes || (rng() % 100u) < kRawMutationPercent)
    {
        return LLVMFuzzerMutate(data, size, max_size);
    }

    uint8_t opts_byte = 0;
    std::string part1;
    std::string part2;
    if (!parse_input_header(data, size, opts_byte, part1, part2, delim))
    {
        return LLVMFuzzerMutate(data, size, max_size);
    }

    const unsigned int choice = rng() % 3u;
    if (choice == 0u)
    {
        opts_byte = static_cast<uint8_t>(rng() & 0xFFu);
    }
    else if (choice == 1u)
    {
        mutate_component(rng, part1, max_size, primary_tokens, primary_count);
    }
    else
    {
        mutate_component(rng, part2, max_size, secondary_tokens, secondary_count);
    }

    std::size_t pos = 0;
    data[pos++] = opts_byte;
    if (pos < max_size)
    {
        const std::size_t copy1 = std::min(part1.size(), max_size - pos);
        if (copy1 > 0)
        {
            std::memcpy(data + pos, part1.data(), copy1);
            pos += copy1;
        }
    }
    if (pos < max_size)
    {
        data[pos++] = static_cast<uint8_t>(delim);
    }
    if (pos < max_size)
    {
        const std::size_t copy2 = std::min(part2.size(), max_size - pos);
        if (copy2 > 0)
        {
            std::memcpy(data + pos, part2.data(), copy2);
            pos += copy2;
        }
    }
    return pos;
}
#endif // defined(JSONCONS_FUZZ_USE_CUSTOM_MUTATOR)

} // namespace jsoncons_fuzz

#endif // JSONCONS_FUZZ_QUERY_COMMON_HPP
