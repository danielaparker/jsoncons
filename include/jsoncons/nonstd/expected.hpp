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

// Integration prerequisites: jsoncons::nonstd::in_place_t,
// JSONCONS_INLINE_CONSTEXPR, JSONCONS_CPP14_CONSTEXPR and JSONCONS_THROW.
namespace jsoncons {
namespace nonstd {

struct unexpect_t
{
    explicit unexpect_t() = default;
};

JSONCONS_INLINE_CONSTEXPR unexpect_t unexpect{};

namespace expected_detail {

template <class To, class... Args>
void construct_at(To* p, Args&&... args)
    noexcept(std::is_nothrow_constructible<To, Args...>::value)
{
    ::new (const_cast<void*>(static_cast<const volatile void*>(p)))
        To(std::forward<Args>(args)...);
}

template <class X>
void destroy_at(X* p) noexcept
{
    p->~X();
}

// On construction, save and destroy the old active union member.
// Unless released, restore it on scope exit (including unwinding).
template <class X>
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
template <class New, class Old, class... Args>
void reinit_impl(New* dest, Old* old, std::integral_constant<int, 0>,
                 Args&&... args)
{
    expected_detail::destroy_at(old);
    expected_detail::construct_at(dest, std::forward<Args>(args)...);
}

// Construct the temporary before changing the active union member.
template <class New, class Old, class... Args>
void reinit_impl(New* dest, Old* old, std::integral_constant<int, 1>,
                 Args&&... args)
{
    New tmp(std::forward<Args>(args)...);
    expected_detail::destroy_at(old);
    expected_detail::construct_at(dest, std::move(tmp));
}

// The old member can be restored if constructing the new member throws.
template <class New, class Old, class... Args>
void reinit_impl(New* dest, Old* old, std::integral_constant<int, 2>,
                 Args&&... args)
{
    rollback_guard<Old> guard(old);
    expected_detail::construct_at(dest, std::forward<Args>(args)...);
    guard.release();
}

template <class New, class Old, class... Args>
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
template <class X, class Y>
void swap_with_backup(X* active_x, Y* inactive_y,
                      Y* active_y, X* inactive_x)
{
    rollback_guard<X> guard(active_x);
    expected_detail::construct_at(inactive_y, std::move(*active_y));
    guard.release();
    expected_detail::destroy_at(active_y);
    expected_detail::construct_at(inactive_x, std::move(guard.get()));
}

template <class T, class E>
void swap_mixed(T* value, E* vacant_error, E* error, T* vacant_value,
                std::true_type)
{
    expected_detail::swap_with_backup(error, vacant_value, value, vacant_error);
}

template <class T, class E>
void swap_mixed(T* value, E* vacant_error, E* error, T* vacant_value,
                std::false_type)
{
    expected_detail::swap_with_backup(value, vacant_error, error, vacant_value);
}

// C++11 ADL-aware swappability and noexcept detection.
using std::swap;

template <class X>
auto adl_swap(X& a, X& b) noexcept(noexcept(swap(a, b)))
    -> decltype(swap(a, b))
{
    swap(a, b);
}

template <class...> struct make_void { using type = void; };

template <class X, class = void>
struct is_swappable : std::false_type {};

template <class X>
struct is_swappable<X, typename make_void<decltype(
    expected_detail::adl_swap(std::declval<X&>(), std::declval<X&>()))>::type>
    : std::true_type {};

template <class X, class = void>
struct is_nothrow_swappable : std::false_type {};

template <class X>
struct is_nothrow_swappable<X, typename make_void<decltype(
    expected_detail::adl_swap(std::declval<X&>(), std::declval<X&>()))>::type>
    : std::integral_constant<bool, noexcept(expected_detail::adl_swap(
        std::declval<X&>(), std::declval<X&>()))> {};

} // namespace expected_detail

template <class T, class E>
class expected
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
    bool has_value_;
    union
    {
        T value_;
        E error_;
    };

    template <class U>
    void assign_value(U&& value)
    {
        if (has_value_)
        {
            value_ = std::forward<U>(value);
        }
        else
        {
            expected_detail::reinit(std::addressof(value_),
                std::addressof(error_), std::forward<U>(value));
            has_value_ = true;
        }
    }

    template <class G>
    void assign_error(G&& error)
    {
        if (!has_value_)
        {
            error_ = std::forward<G>(error);
        }
        else
        {
            expected_detail::reinit(std::addressof(error_),
                std::addressof(value_), std::forward<G>(error));
            has_value_ = false;
        }
    }

    void destroy() noexcept
    {
        if (has_value_)
        {
            expected_detail::destroy_at(std::addressof(value_));
        }
        else
        {
            expected_detail::destroy_at(std::addressof(error_));
        }
    }

public:
    template <class U = T, typename std::enable_if<
        std::is_default_constructible<U>::value, int>::type = 0>
    expected() noexcept(std::is_nothrow_default_constructible<T>::value)
        : has_value_(true), value_() {}

    expected(const T& value)
        noexcept(std::is_nothrow_copy_constructible<T>::value)
        : has_value_(true), value_(value) {}

    expected(T&& value)
        noexcept(std::is_nothrow_move_constructible<T>::value)
        : has_value_(true), value_(std::move(value)) {}

    /*template <class... Args, typename std::enable_if<
        std::is_constructible<T, Args...>::value, int>::type = 0>
    explicit expected(in_place_t, Args&&... args)
        noexcept(std::is_nothrow_constructible<T, Args...>::value)
        : has_value_(true), value_(std::forward<Args>(args)...) {}

    template <class... Args, typename std::enable_if<
        std::is_constructible<E, Args...>::value, int>::type = 0>
    explicit expected(unexpect_t, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : has_value_(false), error_(std::forward<Args>(args)...) {}
*/
template <class Tag, class... Args,
    typename std::enable_if<
        std::is_same<typename std::decay<Tag>::type,
                     in_place_t>::value,
        int>::type = 0,
    typename std::enable_if<
        std::is_constructible<T, Args...>::value,
        int>::type = 0>
explicit expected(Tag&&, Args&&... args)
    noexcept(std::is_nothrow_constructible<T, Args...>::value)
    : has_value_(true),
      value_(std::forward<Args>(args)...)
{
}

    template <class Tag, class... Args,
        typename std::enable_if<
            std::is_same<typename std::decay<Tag>::type,
                         unexpect_t>::value,
            int>::type = 0,
        typename std::enable_if<
            std::is_constructible<E, Args...>::value,
            int>::type = 0>
    explicit expected(Tag&&, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : has_value_(false),
          error_(std::forward<Args>(args)...)
    {
    }

    expected(const expected& other)
        noexcept(std::is_nothrow_copy_constructible<T>::value &&
                 std::is_nothrow_copy_constructible<E>::value)
        : has_value_(other.has_value_)
    {
        if (has_value_)
        {
            using storage_type = typename std::remove_cv<T>::type;

            ::new (static_cast<void*>(std::addressof(
                const_cast<storage_type&>(value_))))
                T(other.value_);
        }
        else
        {
            expected_detail::construct_at(
                std::addressof(error_), other.error_);
        }
    }

    expected(expected&& other)
        noexcept(std::is_nothrow_move_constructible<T>::value &&
                 std::is_nothrow_move_constructible<E>::value)
        : has_value_(other.has_value_)
    {
        if (has_value_)
        {
            using storage_type = typename std::remove_cv<T>::type;

            ::new (static_cast<void*>(std::addressof(
                const_cast<storage_type&>(value_))))
                T(std::move(other.value_));
        }
        else
        {
            expected_detail::construct_at(std::addressof(error_), std::move(other.error_));
        }
    }

    ~expected() noexcept { destroy(); }

    expected& operator=(const expected& other)
    {
        if (this != std::addressof(other))
        {
            if (other.has_value_)
            {
                assign_value(other.value_);
            }
            else
            {
                assign_error(other.error_);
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
                assign_value(std::move(other.value_));
            }
            else
            {
                assign_error(std::move(other.error_));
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
        return value_;
    }

    JSONCONS_CPP14_CONSTEXPR const T& value() const &
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
        return value_;
    }

    JSONCONS_CPP14_CONSTEXPR T&& value() &&
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
        return std::move(value_);
    }

    JSONCONS_CPP14_CONSTEXPR const T&& value() const &&
    {
        if (!has_value_) { JSONCONS_THROW(std::runtime_error("Bad expected access")); }
        return std::move(value_);
    }

    JSONCONS_CPP14_CONSTEXPR E& error() & noexcept
    { assert(!has_value_); return error_; }
    JSONCONS_CPP14_CONSTEXPR const E& error() const & noexcept
    { assert(!has_value_); return error_; }
    JSONCONS_CPP14_CONSTEXPR E&& error() && noexcept
    { assert(!has_value_); return std::move(error_); }
    JSONCONS_CPP14_CONSTEXPR const E&& error() const && noexcept
    { assert(!has_value_); return std::move(error_); }

    JSONCONS_CPP14_CONSTEXPR T& operator*() & noexcept
    { assert(has_value_); return value_; }
    JSONCONS_CPP14_CONSTEXPR const T& operator*() const & noexcept
    { assert(has_value_); return value_; }
    JSONCONS_CPP14_CONSTEXPR T&& operator*() && noexcept
    { assert(has_value_); return std::move(value_); }
    JSONCONS_CPP14_CONSTEXPR const T&& operator*() const && noexcept
    { assert(has_value_); return std::move(value_); }
    JSONCONS_CPP14_CONSTEXPR T* operator->() noexcept
    { assert(has_value_); return std::addressof(value_); }
    JSONCONS_CPP14_CONSTEXPR const T* operator->() const noexcept
    { assert(has_value_); return std::addressof(value_); }

    template <class U = typename std::remove_cv<T>::type>
    JSONCONS_CPP14_CONSTEXPR T value_or(U&& fallback) const &
    {
        return has_value_ ? value_ : static_cast<T>(std::forward<U>(fallback));
    }

    template <class U = typename std::remove_cv<T>::type>
    JSONCONS_CPP14_CONSTEXPR T value_or(U&& fallback) &&
    {
        return has_value_ ? std::move(value_) : static_cast<T>(std::forward<U>(fallback));
    }

    template <class G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) const &
    {
        return !has_value_ ? error_ : static_cast<E>(std::forward<G>(fallback));
    }

    template <class G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) &&
    {
        return !has_value_ ? std::move(error_) : static_cast<E>(std::forward<G>(fallback));
    }

    template <class U = T, typename std::enable_if<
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
            expected_detail::adl_swap(value_, other.value_);
        }
        else if (!has_value_ && !other.has_value_)
        {
            expected_detail::adl_swap(error_, other.error_);
        }
        else
        {
            expected& success = has_value_ ? *this : other;
            expected& failure = has_value_ ? other : *this;
            expected_detail::swap_mixed(std::addressof(success.value_),
                std::addressof(success.error_), std::addressof(failure.error_),
                std::addressof(failure.value_), std::is_nothrow_move_constructible<E>{});
            success.has_value_ = false;
            failure.has_value_ = true;
        }
    }
};

template <class E>
class expected<void, E>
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
    bool has_value_;
    // No active union member in the success state.
    union { E error_; };

    void assign_success() noexcept
    {
        if (!has_value_)
        {
            expected_detail::destroy_at(std::addressof(error_));
            has_value_ = true;
        }
    }

    template <class G>
    void assign_error(G&& error)
    {
        if (has_value_)
        {
            expected_detail::construct_at(std::addressof(error_), std::forward<G>(error));
            has_value_ = false;
        }
        else
        {
            error_ = std::forward<G>(error);
        }
    }

public:
    expected() noexcept : has_value_(true) {}
    explicit expected(in_place_t) noexcept
        : expected()
    {
    }

    template <class Tag, class... Args,
        typename std::enable_if<
            std::is_same<typename std::decay<Tag>::type,
                         unexpect_t>::value,
            int>::type = 0,
        typename std::enable_if<
            std::is_constructible<E, Args...>::value,
            int>::type = 0>
    explicit expected(Tag&&, Args&&... args)
        noexcept(std::is_nothrow_constructible<E, Args...>::value)
        : has_value_(false),
          error_(std::forward<Args>(args)...)
    {
    }

    expected(const expected& other)
        noexcept(std::is_nothrow_copy_constructible<E>::value)
        : has_value_(other.has_value_)
    {
        if (!has_value_)
        {
            expected_detail::construct_at(std::addressof(error_), other.error_);
        }
    }

    expected(expected&& other)
        noexcept(std::is_nothrow_move_constructible<E>::value)
        : has_value_(other.has_value_)
    {
        if (!has_value_)
        {
            expected_detail::construct_at(std::addressof(error_), std::move(other.error_));
        }
    }

    ~expected() noexcept
    {
        if (!has_value_) { expected_detail::destroy_at(std::addressof(error_)); }
    }

    expected& operator=(const expected& other)
    {
        if (this != std::addressof(other))
        {
            if (other.has_value_) { assign_success(); }
            else { assign_error(other.error_); }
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
            else { assign_error(std::move(other.error_)); }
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
    { assert(!has_value_); return error_; }
    JSONCONS_CPP14_CONSTEXPR const E& error() const & noexcept
    { assert(!has_value_); return error_; }
    JSONCONS_CPP14_CONSTEXPR E&& error() && noexcept
    { assert(!has_value_); return std::move(error_); }
    JSONCONS_CPP14_CONSTEXPR const E&& error() const && noexcept
    { assert(!has_value_); return std::move(error_); }

    template <class G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) const &
    {
        return !has_value_ ? error_ : static_cast<E>(std::forward<G>(fallback));
    }

    template <class G = E>
    JSONCONS_CPP14_CONSTEXPR E error_or(G&& fallback) &&
    {
        return !has_value_ ? std::move(error_) : static_cast<E>(std::forward<G>(fallback));
    }

    template <class G = E, typename std::enable_if<
        std::is_move_constructible<G>::value && expected_detail::is_swappable<G>::value,
        int>::type = 0>
    void swap(expected& other)
        noexcept(std::is_nothrow_move_constructible<E>::value &&
                 expected_detail::is_nothrow_swappable<E>::value)
    {
        if (this == std::addressof(other)) { return; }
        if (!has_value_ && !other.has_value_)
        {
            expected_detail::adl_swap(error_, other.error_);
        }
        else if (has_value_ != other.has_value_)
        {
            expected& success = has_value_ ? *this : other;
            expected& failure = has_value_ ? other : *this;
            expected_detail::construct_at(std::addressof(success.error_),
                                           std::move(failure.error_));
            expected_detail::destroy_at(std::addressof(failure.error_));
            success.has_value_ = false;
            failure.has_value_ = true;
        }
    }
};

template <class T, class E>
auto swap(expected<T, E>& lhs, expected<T, E>& rhs)
    noexcept(noexcept(lhs.swap(rhs))) -> decltype(lhs.swap(rhs))
{
    lhs.swap(rhs);
}

} // namespace nonstd
} // namespace jsoncons

#endif // JSONCONS_NONSTD_EXPECTED_HPP
