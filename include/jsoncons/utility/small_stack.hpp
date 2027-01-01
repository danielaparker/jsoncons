// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_UTILITY_SMALLSTACK_HPP
#define JSONCONS_UTILITY_SMALLSTACK_HPP

#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/utility/more_type_traits.hpp>
#include <type_traits>
#include <cassert>

namespace jsoncons { 

template <typename T,
          std::size_t N,
          typename Allocator = std::allocator<T>>
class small_stack
{
public:
    using value_type = T;
    using allocator_type = Allocator;
    using size_type = std::size_t;

private:
    using allocator_traits =
        std::allocator_traits<allocator_type>;

    static_assert(std::is_trivial<T>::value,
                  "T must be trivial");

    static_assert(std::is_trivially_copy_assignable<T>::value,
                  "T must be trivially copy assignable");

    static_assert(std::is_trivially_copy_constructible<T>::value,
                  "T must be trivially copy constructible");

    static_assert(N > 0,
                  "Inline capacity must be positive");

    static_assert(std::is_same<
                      typename allocator_traits::value_type, T
                  >::value,
                  "Allocator value_type must be T");

    static_assert(std::is_same<
                      typename allocator_traits::pointer, T*
                  >::value,
                  "Allocator must use raw pointers");

    allocator_type alloc_;
    value_type local_[N];
    size_type size_{0};
    size_type capacity_{N};
    value_type* data_{local_};

    void grow()
    {
        const size_type max_capacity =
            allocator_traits::max_size(alloc_);

        if (capacity_ >= max_capacity)
        {
            JSONCONS_THROW(std::length_error("small_stack capacity exceeded"));
        }

        const size_type new_capacity =
            capacity_ > max_capacity / 2
                ? max_capacity
                : capacity_ * 2;

        value_type* new_data =
            allocator_traits::allocate(alloc_, new_capacity);

        for (size_type i = 0; i < size_; ++i)
        {
            ::new (static_cast<void*>(new_data + i))
                value_type(data_[i]);
        }

        if (data_ != local_)
        {
            allocator_traits::deallocate(
                alloc_, data_, capacity_);
        }

        data_ = new_data;
        capacity_ = new_capacity;
    }

public:
    small_stack() = default;

    explicit small_stack(const allocator_type& alloc)
        : alloc_(alloc)
    {
    }

    small_stack(const small_stack&) = delete;
    small_stack& operator=(const small_stack&) = delete;

    small_stack(small_stack&&) = delete;
    small_stack& operator=(small_stack&&) = delete;

    ~small_stack()
    {
        if (data_ != local_)
        {
            allocator_traits::deallocate(
                alloc_, data_, capacity_);
        }
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    size_type size() const noexcept
    {
        return size_;
    }

    value_type operator[](size_type pos) const noexcept
    {
        assert(pos < size_);
        return data_[pos];
    }

    void push(value_type value)
    {
        if (size_ == capacity_)
        {
            grow();
        }

        if (data_ == local_)
        {
            data_[size_] = value;
        }
        else
        {
            ::new (static_cast<void*>(data_ + size_))
                value_type(value);
        }

        ++size_;
    }

    value_type pop() noexcept
    {
        assert(!empty());
        return data_[--size_];
    }

    value_type& top() noexcept
    {
        assert(!empty());
        return data_[size_ - 1];
    }

    const value_type& top() const noexcept
    {
        assert(!empty());
        return data_[size_ - 1];
    }

    void clear() noexcept
    {
        size_ = 0;
    }

    size_type capacity() const noexcept
    {
        return capacity_;
    }
};

template <typename Stack>
class scoped_stack
{
public:
    using value_type = typename Stack::value_type;
    using size_type = typename Stack::size_type;
private:
    Stack& stack_;
    const size_type base_;
 
public:

    explicit scoped_stack(Stack& stack) noexcept
        : stack_(stack), base_(stack.size())
    {
    }

    scoped_stack(const scoped_stack&) = delete;
    scoped_stack& operator=(const scoped_stack&) = delete;

    ~scoped_stack() noexcept
    {
        assert(stack_.size() >= base_);

        while (stack_.size() > base_)
        {
            stack_.pop();
        }
    }

    bool empty() const noexcept
    {
        return stack_.size() == base_;
    }

    size_type size() const noexcept
    {
        assert(stack_.size() >= base_);
        return stack_.size() - base_;
    }

    template <typename T>
    void push(T&& value)
    {
        stack_.push(std::forward<T>(value));
    }

    value_type pop() noexcept
    {
        assert(!empty());
        return stack_.pop();
    }

    value_type pop() const noexcept
    {
        assert(!empty());
        return stack_.pop();
    }

    value_type& top() noexcept
    {
        assert(!empty());
        return stack_.top();
    }

    value_type top() const noexcept
    {
        assert(!empty());
        return static_cast<const Stack&>(stack_).top();
    }
};

} // namespace jsoncons

#endif // JSONCONS_UTILITY_SMALLSTACK_HPP
