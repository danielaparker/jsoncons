// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_UTILITY_BLOOM_FILTER_HPP
#define JSONCONS_UTILITY_BLOOM_FILTER_HPP

#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/utility/more_type_traits.hpp>
#include <type_traits>
#include <cassert>
#include <algorithm>

namespace jsoncons { 

template <uint32_t N,
          typename Allocator = std::allocator<uint8_t>>
class bloom_filter
{
public:
    using value_type = uint8_t;
    using size_type = uint32_t;
    using allocator_type = Allocator;

    static constexpr uint32_t max_capacity = uint32_t(1) << 28;

private:
    using allocator_traits =
        std::allocator_traits<allocator_type>;

    static constexpr uint32_t max_capacity_ = uint32_t(1) << 28;

    static_assert(N > 0 && (N & (N - 1)) == 0,
                  "Inline capacity must be a power of two");

    static_assert(N <= max_capacity_,
                  "Inline capacity exceeded");

    static_assert(
        std::is_same<
            typename allocator_traits::value_type,
            value_type
        >::value,
        "Allocator value_type must be uint8_t");

    static_assert(
        std::is_same<
            typename allocator_traits::pointer,
            value_type*
        >::value,
        "Allocator must use raw pointers");

    allocator_type alloc_;
    size_type size_;
    uint32_t bloom_mask_;

    value_type local_[N];
    value_type* data_;

public:
    explicit bloom_filter(
        size_type size,
        const allocator_type& alloc = allocator_type())
        : alloc_(alloc),
          size_(round_capacity(size)),
          bloom_mask_(size_ * 8u - 1u),
          data_(local_)
    {
        if (size_ > N)
        {
            if (size_ > allocator_traits::max_size(alloc_))
            {
                throw std::length_error(
                    "bloom_filter capacity exceeded");
            }

            data_ = allocator_traits::allocate(alloc_, size_);

            for (size_type i = 0; i < size_; ++i)
            {
                ::new (static_cast<void*>(data_ + i))
                    value_type{0};
            }
        }
        else
        {
            std::fill_n(data_, size_, value_type{0});
        }
    }

    bloom_filter(const bloom_filter&) = delete;
    bloom_filter& operator=(const bloom_filter&) = delete;

    bloom_filter(bloom_filter&&) = delete;
    bloom_filter& operator=(bloom_filter&&) = delete;

    ~bloom_filter()
    {
        if (data_ != local_)
        {
            allocator_traits::deallocate(
                alloc_, data_, size_);
        }
    }

    allocator_type get_allocator() const
    {
        return alloc_;
    }

    size_type size() const noexcept
    {
        return size_;
    }

    bool may_contain(uint64_t h) const noexcept
    {
        const uint32_t a = static_cast<uint32_t>(h) & bloom_mask_;
        const uint32_t b = static_cast<uint32_t>(h >> 32) & bloom_mask_;

        return test_bit(a) && test_bit(b);
    }

    void set(uint64_t h) noexcept
    {
        const uint32_t a = static_cast<uint32_t>(h) & bloom_mask_;
        const uint32_t b = static_cast<uint32_t>(h >> 32) & bloom_mask_;

        set_bit(a);
        set_bit(b);
    }

    bool test_and_set(uint64_t h) noexcept
    {
        const uint32_t a = static_cast<uint32_t>(h) & bloom_mask_;
        const uint32_t b = static_cast<uint32_t>(h >> 32) & bloom_mask_;

        const bool found = test_bit(a) && test_bit(b);

        if (!found)
        {
            set_bit(a);
            set_bit(b);
        }

        return found;
    }

    void clear() noexcept
    {
        std::fill_n(data_, size_, value_type{0});
    }

private:
    static size_type round_capacity(size_type size)
    {
        if (size <= N)
        {
            return N;
        }

        if (size > max_capacity_)
        {
            throw std::length_error(
                "bloom_filter capacity exceeded");
        }

        --size;
        size |= size >> 1;
        size |= size >> 2;
        size |= size >> 4;
        size |= size >> 8;
        size |= size >> 16;

        return size + 1;
    }

    bool test_bit(uint32_t i) const noexcept
    {
        return (data_[i >> 3] & (uint8_t(1) << (i & 7))) != 0;
    }

    void set_bit(uint32_t i) noexcept
    {
        data_[i >> 3] |= uint8_t(1) << (i & 7);
    }
};

template <uint32_t N, typename Allocator>
constexpr uint32_t bloom_filter<N, Allocator>::max_capacity;

} // namespace jsoncons

#endif // JSONCONS_UTILITY_BLOOM_FILTER_HPP
