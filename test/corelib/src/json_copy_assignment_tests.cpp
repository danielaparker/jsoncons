// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <string>
#include <catch/catch.hpp>

using jsoncons::byte_string_arg;

namespace {

    bool fail_allocations = false;

    template <typename T>
    struct failing_allocator
    {
        using value_type = T;

        failing_allocator() noexcept = default;

        template <typename U>
        failing_allocator(const failing_allocator<U>&) noexcept {}

        T* allocate(std::size_t n)
        {
            if (fail_allocations)
            {
                throw std::bad_alloc();
            }
            return std::allocator<T>{}.allocate(n);
        }

        void deallocate(T* p, std::size_t n) noexcept
        {
            std::allocator<T>{}.deallocate(p, n);
        }

        friend bool operator==(const failing_allocator&, const failing_allocator&) noexcept { return true; }
        friend bool operator!=(const failing_allocator&, const failing_allocator&) noexcept { return false; }
    };

    using failing_json = jsoncons::basic_json<char, jsoncons::sorted_policy, failing_allocator<char>>;

} // namespace

TEST_CASE("json copy assignment leaves the target unchanged if allocation fails")
{
    const failing_json str("a string that is too long to be stored inline");
    const failing_json bytes(byte_string_arg, std::string(64, 'x'));
    const failing_json array = failing_json::parse("[1,2,3]");

    for (const failing_json* target : {&str, &bytes, &array})
    {
        for (const failing_json* source : {&str, &bytes, &array})
        {
            if (target == &array && source == &array)
            {
                continue; // element-wise assignment, not covered by this change
            }
            failing_json value = *target;

            fail_allocations = true;
            CHECK_THROWS_AS(value = *source, std::bad_alloc);
            fail_allocations = false;

            CHECK(value == *target);
        }
    }
}
