// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#ifndef JSONCONS_TEST_COMMON_THROWING_ALLOCATOR_HPP
#define JSONCONS_TEST_COMMON_THROWING_ALLOCATOR_HPP

#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>

struct throwing_allocator_state
{
    int countdown{-1};
};

template <typename T>
class throwing_allocator
{
    throwing_allocator_state* state_{nullptr};

    template <typename U>
    friend class throwing_allocator;

public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using propagate_on_container_copy_assignment = std::true_type;
    using propagate_on_container_move_assignment = std::true_type;
    using propagate_on_container_swap = std::true_type;
    using is_always_equal = std::false_type;

    template <typename U>
    struct rebind
    {
        using other = throwing_allocator<U>;
    };

    throwing_allocator() noexcept = default;

    explicit throwing_allocator(throwing_allocator_state* state) noexcept
        : state_(state)
    {
    }

    template <typename U>
    throwing_allocator(const throwing_allocator<U>& other) noexcept
        : state_(other.state_)
    {
    }

    T* allocate(size_type n)
    {
#if defined(_MSVC_STL_VERSION) && defined(_ITERATOR_DEBUG_LEVEL) && _ITERATOR_DEBUG_LEVEL != 0
        if (std::is_same<T, std::_Container_proxy>::value)
        {
            return std::allocator<T>().allocate(n);
        }
#endif
        if (state_ != nullptr)
        {
            if (state_->countdown == 0)
            {
                state_->countdown = -1;
                throw std::bad_alloc();
            }
            if (state_->countdown > 0)
            {
                --state_->countdown;
            }
        }
        return std::allocator<T>().allocate(n);
    }

    void deallocate(T* ptr, size_type n) noexcept
    {
        std::allocator<T>().deallocate(ptr, n);
    }

    friend bool operator==(const throwing_allocator& lhs, const throwing_allocator& rhs) noexcept
    {
        return lhs.state_ == rhs.state_;
    }

    friend bool operator!=(const throwing_allocator& lhs, const throwing_allocator& rhs) noexcept
    {
        return lhs.state_ != rhs.state_;
    }
};

#endif // JSONCONS_TEST_COMMON_THROWING_ALLOCATOR_HPP
