#ifndef JSONCONS_NONSTD_EXPECTED_HPP
#define JSONCONS_NONSTD_EXPECTED_HPP

#include <cassert>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/nonstd/utility.hpp>

namespace jsoncons {
namespace nonstd {

struct unexpect_t
{
    explicit unexpect_t() = default;
};

JSONCONS_INLINE_CONSTEXPR unexpect_t unexpect{};

namespace expected_detail {

template <typename To, typename... Args>
void construct_at(To* p, Args&&... args)
    noexcept(std::is_nothrow_constructible<To, Args...>::value)
{
    ::new (const_cast<void*>(static_cast<const volatile void*>(p)))
        To(std::forward<Args>(args)...);
}

template <typename X>
void destroy_at(X* p) noexcept
{
    p->~X();
}

// On construction, save and destroy the old active union member.
// Unless released, restore it on scope exit (including unwinding).
template <typename X>
class rollback_guard
{
    static_assert(std::is_nothrow_move_constructible<X>::value,
                  "Rollback requires nothrow move construction");
    X* old_;
    X saved_;
public:
    explicit rollback_guard(X* old) noexcept
        : old_(old), saved_(std::move(*old))
    {
        expected_detail::destroy_at(old_);
    }

    rollback_guard(const rollback_guard&) = delete;
    rollback_guard& operator=(const rollback_guard&) = delete;

    ~rollback_guard() noexcept
    {
        if (old_ != nullptr)
        {
            expected_detail::construct_at(old_, std::move(saved_));
        }
    }

    void release() noexcept { old_ = nullptr; }
    X& get() noexcept { return saved_; }
};

// Direct construction is nonthrowing.
template <typename New, typename Old, typename... Args>
void reinit_impl(New* dest, Old* old, std::integral_constant<int, 0>,
                 Args&&... args)
{
    expected_detail::destroy_at(old);
    expected_detail::construct_at(dest, std::forward<Args>(args)...);
}

// Construct the temporary before changing the active union member.
template <typename New, typename Old, typename... Args>
void reinit_impl(New* dest, Old* old, std::integral_constant<int, 1>,
                 Args&&... args)
{
    New tmp(std::forward<Args>(args)...);
    expected_detail::destroy_at(old);
    expected_detail::construct_at(dest, std::move(tmp));
}

// The old member can be restored if constructing the new member throws.
template <typename New, typename Old, typename... Args>
void reinit_impl(New* dest, Old* old, std::integral_constant<int, 2>,
                 Args&&... args)
{
    rollback_guard<Old> guard(old);
    expected_detail::construct_at(dest, std::forward<Args>(args)...);
    guard.release();
}

template <typename New, typename Old, typename... Args>
void reinit(New* dest, Old* old, Args&&... args)
{
    using strategy = std::integral_constant<int,
        std::is_nothrow_constructible<New, Args...>::value ? 0 :
        std::is_nothrow_move_constructible<New>::value ? 1 : 2>;
    static_assert(std::is_nothrow_constructible<New, Args...>::value ||
                  std::is_nothrow_move_constructible<New>::value ||
                  std::is_nothrow_move_constructible<Old>::value,
                  "Cannot safely change the active expected member");
    expected_detail::reinit_impl(dest, old, strategy{},
                                 std::forward<Args>(args)...);
}

// Mixed-state swap: X has a nonthrowing move constructor; Y may throw.
// Each pair of pointers addresses the union members of one expected.
template <typename X, typename Y>
void swap_with_backup(X* active_x, Y* inactive_y,
                      Y* active_y, X* inactive_x)
{
    rollback_guard<X> guard(active_x);
    expected_detail::construct_at(inactive_y, std::move(*active_y));
    guard.release();
    expected_detail::destroy_at(active_y);
    expected_detail::construct_at(inactive_x, std::move(guard.get()));
}

template <typename T, typename E>
void swap_mixed(T* value, E* vacant_error, E* error, T* vacant_value,
                std::true_type)
{
    expected_detail::swap_with_backup(error, vacant_value, value, vacant_error);
}

template <typename T, typename E>
void swap_mixed(T* value, E* vacant_error, E* error, T* vacant_value,
                std::false_type)
{
    expected_detail::swap_with_backup(value, vacant_error, error, vacant_value);
}

// C++11 ADL-aware swappability and noexcept detection.
using std::swap;

template <typename X>
auto adl_swap(X& a, X& b) noexcept(noexcept(swap(a, b)))
    -> decltype(swap(a, b))
{
    swap(a, b);
}

template <typename...> struct make_void { using type = void; };

template <typename X, typename = void>
struct is_swappable : std::false_type {};

template <typename X>
struct is_swappable<X, typename make_void<decltype(
    expected_detail::adl_swap(std::declval<X&>(), std::declval<X&>()))>::type>
    : std::true_type {};

template <typename X, typename = void>
struct is_nothrow_swappable : std::false_type {};

template <typename X>
struct is_nothrow_swappable<X, typename make_void<decltype(
    expected_detail::adl_swap(std::declval<X&>(), std::declval<X&>()))>::type>
    : std::integral_constant<bool, noexcept(expected_detail::adl_swap(
        std::declval<X&>(), std::declval<X&>()))> {};

// The union itself never destroys its active member. The storage layer
// does that when necessary. An empty union is used only while constructing
// a copy or move; if that construction throws, no member is destroyed.
struct empty_init_t {};
struct copy_init_t {};
struct move_init_t {};
struct void_value {};

template <typename T, typename E,
          bool = std::is_trivially_destructible<T>::value &&
                 std::is_trivially_destructible<E>::value>
union expected_union
{
    T value_;
    E error_;

    explicit expected_union(empty_init_t) noexcept {}

    template <typename... Args>
    explicit expected_union(in_place_t, Args&&... args)
        noexcept(std::is_nothrow_constructible<T, Args...>::value)
        : value_(std::forward<Args>(args)...) {}

    template <typename... Args>
    explicit expected_union(unexpect_t, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : error_(std::forward<Args>(args)...) {}

    expected_union(const expected_union&) = default;
    expected_union(expected_union&&) = default;
    ~expected_union() = default;
};

template <typename T, typename E>
union expected_union<T, E, false>
{
    T value_;
    E error_;

    explicit expected_union(empty_init_t) noexcept {}

    template <typename... Args>
    explicit expected_union(in_place_t, Args&&... args)
        noexcept(std::is_nothrow_constructible<T, Args...>::value)
        : value_(std::forward<Args>(args)...) {}

    template <typename... Args>
    explicit expected_union(unexpect_t, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : error_(std::forward<Args>(args)...) {}

    expected_union(const expected_union&) = default;
    expected_union(expected_union&&) = default;

    // Active-member destruction is performed by expected_storage.
    ~expected_union() noexcept {}
};

// Tagged copy/move constructors construct the active member directly.
// If its constructor throws, expected_storage has not finished construction,
// so its destructor will not attempt to destroy an unconstructed member.
template <typename T, typename E>
struct expected_storage_common
{
    bool has_value_;
    expected_union<T, E> data_;

    template <typename... Args>
    explicit expected_storage_common(in_place_t tag, Args&&... args)
        noexcept(std::is_nothrow_constructible<T, Args...>::value)
        : has_value_(true), data_(tag, std::forward<Args>(args)...) {}

    template <typename... Args>
    explicit expected_storage_common(unexpect_t tag, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : has_value_(false), data_(tag, std::forward<Args>(args)...) {}

    expected_storage_common(copy_init_t, const expected_storage_common& other)
        noexcept(std::is_nothrow_copy_constructible<T>::value &&
                 std::is_nothrow_copy_constructible<E>::value)
        : has_value_(other.has_value_), data_(empty_init_t{})
    {
        if (has_value_)
        {
            expected_detail::construct_at(std::addressof(data_.value_),
                                            other.data_.value_);
        }
        else
        {
            expected_detail::construct_at(std::addressof(data_.error_),
                                            other.data_.error_);
        }
    }

    expected_storage_common(move_init_t, expected_storage_common&& other)
        noexcept(std::is_nothrow_move_constructible<T>::value &&
                 std::is_nothrow_move_constructible<E>::value)
        : has_value_(other.has_value_), data_(empty_init_t{})
    {
        if (has_value_)
        {
            expected_detail::construct_at(std::addressof(data_.value_),
                                            std::move(other.data_.value_));
        }
        else
        {
            expected_detail::construct_at(std::addressof(data_.error_),
                                            std::move(other.data_.error_));
        }
    }

    expected_storage_common(const expected_storage_common&) = default;
    expected_storage_common(expected_storage_common&&) = default;
};

// Destruction, copy construction, and move construction are selected
// independently, so a nontrivial operation does not force the others
// to be user-provided.
template <typename T, typename E,
          bool = std::is_trivially_destructible<T>::value &&
                 std::is_trivially_destructible<E>::value>
struct expected_storage : expected_storage_common<T, E>
{
    using base_type = expected_storage_common<T, E>;
    using base_type::base_type;

    expected_storage(const expected_storage&) = default;
    expected_storage(expected_storage&&) = default;
    ~expected_storage() = default;
};

template <typename T, typename E>
struct expected_storage<T, E, false> : expected_storage_common<T, E>
{
    using base_type = expected_storage_common<T, E>;
    using base_type::base_type;

    expected_storage(const expected_storage&) = default;
    expected_storage(expected_storage&&) = default;

    ~expected_storage() noexcept
    {
        if (this->has_value_)
        {
            expected_detail::destroy_at(std::addressof(this->data_.value_));
        }
        else
        {
            expected_detail::destroy_at(std::addressof(this->data_.error_));
        }
    }
};

// 0: trivial; 1: nontrivial but available; 2: unavailable.
template <typename T, typename E>
struct copy_kind : std::integral_constant<int,
    std::is_trivially_copy_constructible<T>::value &&
    std::is_trivially_copy_constructible<E>::value ? 0 :
    std::is_copy_constructible<T>::value &&
    std::is_copy_constructible<E>::value ? 1 : 2> {};

template <typename T, typename E>
struct move_kind : std::integral_constant<int,
    std::is_trivially_move_constructible<T>::value &&
    std::is_trivially_move_constructible<E>::value ? 0 :
    std::is_move_constructible<T>::value &&
    std::is_move_constructible<E>::value ? 1 : 2> {};

template <typename T, typename E, int = copy_kind<T, E>::value>
struct expected_copy_base : expected_storage<T, E>
{
    using base_type = expected_storage<T, E>;
    using base_type::base_type;

    expected_copy_base(const expected_copy_base&) = default;
    expected_copy_base(expected_copy_base&&) = default;
};

template <typename T, typename E>
struct expected_copy_base<T, E, 1> : expected_storage<T, E>
{
    using base_type = expected_storage<T, E>;
    using base_type::base_type;

    expected_copy_base(const expected_copy_base& other)
        noexcept(std::is_nothrow_copy_constructible<T>::value &&
                 std::is_nothrow_copy_constructible<E>::value)
        : base_type(copy_init_t{}, other) {}

    expected_copy_base(expected_copy_base&&) = default;
};

template <typename T, typename E>
struct expected_copy_base<T, E, 2> : expected_storage<T, E>
{
    using base_type = expected_storage<T, E>;
    using base_type::base_type;

    expected_copy_base(const expected_copy_base&) = delete;
    expected_copy_base(expected_copy_base&&) = default;
};

template <typename T, typename E, int = move_kind<T, E>::value>
struct expected_move_base : expected_copy_base<T, E>
{
    using base_type = expected_copy_base<T, E>;
    using base_type::base_type;

    expected_move_base(const expected_move_base&) = default;
    expected_move_base(expected_move_base&&) = default;
};

template <typename T, typename E>
struct expected_move_base<T, E, 1> : expected_copy_base<T, E>
{
    using base_type = expected_copy_base<T, E>;
    using base_type::base_type;

    expected_move_base(const expected_move_base&) = default;

    expected_move_base(expected_move_base&& other)
        noexcept(std::is_nothrow_move_constructible<T>::value &&
                 std::is_nothrow_move_constructible<E>::value)
        : base_type(move_init_t{}, std::move(other)) {}
};

template <typename T, typename E>
struct expected_move_base<T, E, 2> : expected_copy_base<T, E>
{
    using base_type = expected_copy_base<T, E>;
    using base_type::base_type;

    expected_move_base(const expected_move_base&) = default;
    // A deleted defaulted move constructor in expected can fall back to
    // copying if the value and error are copyable.
    expected_move_base(expected_move_base&&) = delete;
};

} // namespace expected_detail

template <typename T, typename E>
class expected : private expected_detail::expected_move_base<T, E>
{
    static_assert(std::is_object<T>::value && !std::is_array<T>::value,
                  "T must be a non-array object type or void");
    static_assert(std::is_object<E>::value && !std::is_array<E>::value &&
                  !std::is_const<E>::value && !std::is_volatile<E>::value,
                  "E must be a non-cv-qualified, non-array object type");
    static_assert(std::is_nothrow_destructible<T>::value &&
                  std::is_nothrow_destructible<E>::value,
                  "expected requires nonthrowing destructors");
public:
    using value_type = T;
    using error_type = E;

private:
    using base_type = expected_detail::expected_move_base<T, E>;
    using base_type::has_value_;
    using base_type::data_;

    template <typename U>
    void assign_value(U&& value)
    {
        if (has_value_)
        {
            data_.value_ = std::forward<U>(value);
        }
        else
        {
            expected_detail::reinit(std::addressof(data_.value_),
                std::addressof(data_.error_), std::forward<U>(value));
            has_value_ = true;
        }
    }

    template <typename G>
    void assign_error(G&& error)
    {
        if (!has_value_)
        {
            data_.error_ = std::forward<G>(error);
        }
        else
        {
            expected_detail::reinit(std::addressof(data_.error_),
                std::addressof(data_.value_), std::forward<G>(error));
            has_value_ = false;
        }
    }

public:
    template <typename U = T, typename std::enable_if<
        std::is_default_constructible<U>::value, int>::type = 0>
    expected() noexcept(std::is_nothrow_default_constructible<T>::value)
        : base_type(in_place_t{}) {}

    expected(const T& value)
        noexcept(std::is_nothrow_copy_constructible<T>::value)
        : base_type(in_place_t{}, value) {}

    expected(T&& value)
        noexcept(std::is_nothrow_move_constructible<T>::value)
        : base_type(in_place_t{}, std::move(value)) {}

    template <typename Tag, typename... Args,
    typename std::enable_if<
        std::is_same<typename std::decay<Tag>::type,
                     in_place_t>::value,
        int>::type = 0,
    typename std::enable_if<
        std::is_constructible<T, Args...>::value,
        int>::type = 0>
    explicit expected(Tag&&, Args&&... args)
        noexcept(std::is_nothrow_constructible<T, Args...>::value)
        : base_type(in_place_t{}, std::forward<Args>(args)...)
    {
    }

    template <typename Tag, typename... Args,
        typename std::enable_if<
            std::is_same<typename std::decay<Tag>::type,
                         unexpect_t>::value,
            int>::type = 0,
        typename std::enable_if<
            std::is_constructible<E, Args...>::value,
            int>::type = 0>
    explicit expected(Tag&&, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : base_type(unexpect_t{}, std::forward<Args>(args)...)
    {
    }

    expected(const expected&) = default;
    expected(expected&&) = default;
    ~expected() = default;

    expected& operator=(const expected& other)
    {
        if (this != std::addressof(other))
        {
            if (other.has_value_)
            {
                assign_value(other.data_.value_);
            }
            else
            {
                assign_error(other.data_.error_);
            }
        }
        return *this;
    }

    expected& operator=(expected&& other)
        noexcept(std::is_nothrow_move_constructible<T>::value &&
                 std::is_nothrow_move_constructible<E>::value &&
                 std::is_nothrow_move_assignable<T>::value &&
                 std::is_nothrow_move_assignable<E>::value)
    {
        if (this != std::addressof(other))
        {
            if (other.has_value_)
            {
                assign_value(std::move(other.data_.value_));
            }
            else
            {
                assign_error(std::move(other.data_.error_));
            }
        }
        return *this;
    }

    expected& operator=(const T& value)
    {
        assign_value(value);
        return *this;
    }

    expected& operator=(T&& value)
    {
        assign_value(std::move(value));
        return *this;
    }

    constexpr explicit operator bool() const noexcept { return has_value_; }
    constexpr bool has_value() const noexcept { return has_value_; }

    JSONCONS_CPP14_CONSTEXPR T& value() &
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
        return data_.value_;
    }

    JSONCONS_CPP14_CONSTEXPR const T& value() const &
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
        return data_.value_;
    }

    JSONCONS_CPP14_CONSTEXPR T&& value() &&
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
        return std::move(data_.value_);
    }

    JSONCONS_CPP14_CONSTEXPR const T&& value() const &&
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
        return std::move(data_.value_);
    }

    JSONCONS_CPP14_CONSTEXPR E& error() & noexcept
    { assert(!has_value_); return data_.error_; }
    JSONCONS_CPP14_CONSTEXPR const E& error() const & noexcept
    { assert(!has_value_); return data_.error_; }
    JSONCONS_CPP14_CONSTEXPR E&& error() && noexcept
    { assert(!has_value_); return std::move(data_.error_); }
    JSONCONS_CPP14_CONSTEXPR const E&& error() const && noexcept
    { assert(!has_value_); return std::move(data_.error_); }

    JSONCONS_CPP14_CONSTEXPR T& operator*() & noexcept
    { assert(has_value_); return data_.value_; }
    JSONCONS_CPP14_CONSTEXPR const T& operator*() const & noexcept
    { assert(has_value_); return data_.value_; }
    JSONCONS_CPP14_CONSTEXPR T&& operator*() && noexcept
    { assert(has_value_); return std::move(data_.value_); }
    JSONCONS_CPP14_CONSTEXPR const T&& operator*() const && noexcept
    { assert(has_value_); return std::move(data_.value_); }
    JSONCONS_CPP14_CONSTEXPR T* operator->() noexcept
    { assert(has_value_); return std::addressof(data_.value_); }
    JSONCONS_CPP14_CONSTEXPR const T* operator->() const noexcept
    { assert(has_value_); return std::addressof(data_.value_); }

    template <typename U = typename std::remove_cv<T>::type>
    JSONCONS_CPP14_CONSTEXPR T value_or(U&& fallback) const &
    {
        return has_value_ ? data_.value_ : static_cast<T>(std::forward<U>(fallback));
    }

    template <typename U = typename std::remove_cv<T>::type>
    JSONCONS_CPP14_CONSTEXPR T value_or(U&& fallback) &&
    {
        return has_value_ ? std::move(data_.value_) : static_cast<T>(std::forward<U>(fallback));
    }

    template <typename G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) const &
    {
        return !has_value_ ? data_.error_ : static_cast<E>(std::forward<G>(fallback));
    }

    template <typename G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) &&
    {
        return !has_value_ ? std::move(data_.error_) : static_cast<E>(std::forward<G>(fallback));
    }

    template <typename U = T, typename std::enable_if<
        std::is_move_constructible<U>::value && std::is_move_constructible<E>::value &&
        expected_detail::is_swappable<U>::value && expected_detail::is_swappable<E>::value &&
        (std::is_nothrow_move_constructible<U>::value ||
         std::is_nothrow_move_constructible<E>::value), int>::type = 0>
    void swap(expected& other)
        noexcept(std::is_nothrow_move_constructible<T>::value &&
                 std::is_nothrow_move_constructible<E>::value &&
                 expected_detail::is_nothrow_swappable<T>::value &&
                 expected_detail::is_nothrow_swappable<E>::value)
    {
        if (this == std::addressof(other)) { return; }
        if (has_value_ && other.has_value_)
        {
            expected_detail::adl_swap(data_.value_, other.data_.value_);
        }
        else if (!has_value_ && !other.has_value_)
        {
            expected_detail::adl_swap(data_.error_, other.data_.error_);
        }
        else
        {
            expected& success = has_value_ ? *this : other;
            expected& failure = has_value_ ? other : *this;
            expected_detail::swap_mixed(std::addressof(success.data_.value_),
                std::addressof(success.data_.error_), std::addressof(failure.data_.error_),
                std::addressof(failure.data_.value_), std::is_nothrow_move_constructible<E>{});
            success.has_value_ = false;
            failure.has_value_ = true;
        }
    }
};

template <typename E>
class expected<void, E>
    : private expected_detail::expected_move_base<expected_detail::void_value, E>
{
    static_assert(std::is_object<E>::value && !std::is_array<E>::value &&
                  !std::is_const<E>::value && !std::is_volatile<E>::value,
                  "E must be a non-cv-qualified, non-array object type");
    static_assert(std::is_nothrow_destructible<E>::value,
                  "expected requires a nonthrowing destructor");
public:
    using value_type = void;
    using error_type = E;

private:
    using base_type = expected_detail::expected_move_base<expected_detail::void_value, E>;
    using base_type::has_value_;
    using base_type::data_;
    // The success state has an active, trivial void_value marker.

    void assign_success() noexcept
    {
        if (!has_value_)
        {
            expected_detail::reinit(std::addressof(data_.value_), std::addressof(data_.error_));
            has_value_ = true;
        }
    }

    template <typename G>
    void assign_error(G&& error)
    {
        if (has_value_)
        {
            expected_detail::reinit(std::addressof(data_.error_),
                std::addressof(data_.value_), std::forward<G>(error));
            has_value_ = false;
        }
        else
        {
            data_.error_ = std::forward<G>(error);
        }
    }

public:
    expected() noexcept : base_type(in_place_t{}) {}
    explicit expected(in_place_t) noexcept
        : expected()
    {
    }

    template <typename Tag, typename... Args,
        typename std::enable_if<
            std::is_same<typename std::decay<Tag>::type,
                         unexpect_t>::value,
            int>::type = 0,
        typename std::enable_if<
            std::is_constructible<E, Args...>::value,
            int>::type = 0>
    explicit expected(Tag&&, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : base_type(unexpect_t{}, std::forward<Args>(args)...)
    {
    }

    expected(const expected&) = default;
    expected(expected&&) = default;
    ~expected() = default;

    expected& operator=(const expected& other)
    {
        if (this != std::addressof(other))
        {
            if (other.has_value_) { assign_success(); }
            else { assign_error(other.data_.error_); }
        }
        return *this;
    }

    expected& operator=(expected&& other)
        noexcept(std::is_nothrow_move_constructible<E>::value &&
                 std::is_nothrow_move_assignable<E>::value)
    {
        if (this != std::addressof(other))
        {
            if (other.has_value_) { assign_success(); }
            else { assign_error(std::move(other.data_.error_)); }
        }
        return *this;
    }

    constexpr explicit operator bool() const noexcept { return has_value_; }
    constexpr bool has_value() const noexcept { return has_value_; }

    JSONCONS_CPP14_CONSTEXPR void value() const
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
    }

    JSONCONS_CPP14_CONSTEXPR void operator*() const noexcept
    { assert(has_value_); }

    JSONCONS_CPP14_CONSTEXPR E& error() & noexcept
    { assert(!has_value_); return data_.error_; }
    JSONCONS_CPP14_CONSTEXPR const E& error() const & noexcept
    { assert(!has_value_); return data_.error_; }
    JSONCONS_CPP14_CONSTEXPR E&& error() && noexcept
    { assert(!has_value_); return std::move(data_.error_); }
    JSONCONS_CPP14_CONSTEXPR const E&& error() const && noexcept
    { assert(!has_value_); return std::move(data_.error_); }

    template <typename G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) const &
    {
        return !has_value_ ? data_.error_ : static_cast<E>(std::forward<G>(fallback));
    }

    template <typename G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) &&
    {
        return !has_value_ ? std::move(data_.error_) : static_cast<E>(std::forward<G>(fallback));
    }

    template <typename G = E, typename std::enable_if<
        std::is_move_constructible<G>::value && expected_detail::is_swappable<G>::value,
        int>::type = 0>
    void swap(expected& other)
        noexcept(std::is_nothrow_move_constructible<E>::value &&
                 expected_detail::is_nothrow_swappable<E>::value)
    {
        if (this == std::addressof(other)) { return; }
        if (!has_value_ && !other.has_value_)
        {
            expected_detail::adl_swap(data_.error_, other.data_.error_);
        }
        else if (has_value_ != other.has_value_)
        {
            expected& success = has_value_ ? *this : other;
            expected& failure = has_value_ ? other : *this;
            expected_detail::swap_mixed(std::addressof(success.data_.value_),
                std::addressof(success.data_.error_), std::addressof(failure.data_.error_),
                std::addressof(failure.data_.value_), std::is_nothrow_move_constructible<E>{});
            success.has_value_ = false;
            failure.has_value_ = true;
        }
    }
};

template <typename T, typename E>
auto swap(expected<T, E>& lhs, expected<T, E>& rhs)
    noexcept(noexcept(lhs.swap(rhs))) -> decltype(lhs.swap(rhs))
{
    lhs.swap(rhs);
}

} // namespace nonstd
} // namespace jsoncons

#endif // JSONCONS_NONSTD_EXPECTED_HPP
