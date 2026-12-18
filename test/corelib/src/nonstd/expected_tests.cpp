#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <cassert>

#include <catch/catch.hpp>
#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/nonstd/expected.hpp>

using jsoncons::nonstd::expected;
using jsoncons::nonstd::in_place;
using jsoncons::nonstd::unexpect;

struct immovable
{
    immovable() = default;
    immovable(const immovable&) = delete;
    immovable(immovable&&) = delete;
};

// Nonthrowing move and throwing copy (strategy 1) or potentially throwing
// move and copy (strategy 2 when the other alternative has nothrow move).
template<bool NoThrowMove>
struct tracked
{
    static int alive;
    static bool fail_copy;
    static bool fail_move;
    int n;

    explicit tracked(int n = 0) noexcept : n(n) { ++alive; }
    tracked(const tracked& other) : n(other.n)
    {
        if (fail_copy) { JSONCONS_THROW(std::runtime_error("copy")); }
        ++alive;
    }
    tracked(tracked&& other) noexcept(NoThrowMove) : n(other.n)
    {
        check_move(std::integral_constant<bool, NoThrowMove>{});
        other.n = -1;
        ++alive;
    }
    static void check_move(std::true_type) noexcept {}
    static void check_move(std::false_type)
    {
        if (fail_move) { JSONCONS_THROW(std::runtime_error("move")); }
    }
    tracked& operator=(const tracked& other) { n = other.n; return *this; }
    tracked& operator=(tracked&& other) noexcept { n = other.n; other.n = -1; return *this; }
    ~tracked() noexcept { --alive; }
    tracked* operator&() = delete;
    const tracked* operator&() const = delete;
};
template<bool B> int tracked<B>::alive = 0;
template<bool B> bool tracked<B>::fail_copy = false;
template<bool B> bool tracked<B>::fail_move = false;
using safe = tracked<true>;
using risky = tracked<false>;

namespace custom {
struct adl_only {
    int n;
    explicit adl_only(int n = 0) : n(n) {}
    adl_only(adl_only&& other) noexcept : n(other.n) {}
    adl_only& operator=(adl_only&&) = delete;
};
void swap(adl_only& a, adl_only& b) noexcept { using std::swap; swap(a.n,b.n); }
}

TEST_CASE("jsoncons::expected regular_tests")
{
    expected<immovable, int> imm;
    assert(imm.has_value());
    expected<const int, int> ci(4);
    expected<const int, int> c2(ci);
    assert(*c2 == 4);
    expected<std::string, std::string> val("one"), val2("two");
    expected<std::string, std::string> err(unexpect, "error"), err2(unexpect, "other");
    val.swap(val2);
    assert((*val == "two" && *val2 == "one"));
    err.swap(err2);
    assert((err.error() == "other" && err2.error() == "error"));
    val.swap(err);
    assert(!val && val.error() == "other" && err && *err == "two");
    err.swap(val);
    assert(val && *val == "two" && !err && err.error() == "other");
    val = val2;
    assert(*val == "one");
    val = err;
    assert(!val && val.error() == "other");
    val = err2;
    assert(!val && val.error() == "error");
    val = val2;
    assert(val && *val == "one");
    val = std::move(err);
    assert(!val && val.error() == "other");
    val = std::move(val2);
    assert(val && *val == "one");
    auto& val_alias = val;
    val = std::move(val_alias);
    assert(val && *val == "one");
    auto& alias = err2;
    err2 = alias;
    assert(!err2 && err2.error() == "error");
    auto& err_alias = err2;
    err2 = std::move(err_alias);
    assert(!err2 && err2.error() == "error");
    std::string fallback("fallback");
    assert(err2.value_or(fallback) == "fallback" && fallback == "fallback");
    assert(val.error_or(fallback) == "fallback" && fallback == "fallback");
    assert(std::move(val).value_or(fallback) == "one");
    expected<std::unique_ptr<int>, std::unique_ptr<int>> m(in_place, new int(1));
    expected<std::unique_ptr<int>, std::unique_ptr<int>> n(unexpect, new int(2));
    swap(m,n);
    assert(!m && *m.error() == 2 && n && **n == 1);
    auto p(std::move(m));
    assert(!p && *p.error() == 2);
    m = std::move(n);
    assert(m && **m == 1);
    n = std::move(p);
    assert(!n && *n.error() == 2);
    assert(*std::move(m).value_or(std::unique_ptr<int>(new int(8))) == 1);
    static_assert(std::is_same<decltype(*std::move(val)), std::string&&>::value, "rvalue deref");
    static_assert(std::is_same<decltype(*std::move(static_cast<const decltype(val)&>(val))), const std::string&&>::value, "const rvalue deref");
    static_assert(!std::is_convertible<decltype(val), bool>::value, "explicit bool");
    expected<expected<int, int>, int> nested(in_place, 9), nested2(in_place, 10);
    swap(nested, nested2);
    assert(**nested == 10 && **nested2 == 9);
    expected<custom::adl_only, int> a(in_place,1), b(in_place,2), c(unexpect, 3);
    static_assert(noexcept(a.swap(b)), "ADL noexcept swap");
    swap(a,b);
    assert(a->n == 2 && b->n == 1);
    swap(a,c);
    assert(!a && a.error() == 3 && c && c->n == 2);
}

TEST_CASE("jsoncons::expected void tests")
{
    expected<void, std::unique_ptr<int>> a, b(unexpect, new int(5));
    a.value();
    *a;
    swap(a,b);
    assert(!a && *a.error() == 5 && b);
    expected<void, std::unique_ptr<int>> c(std::move(a));
    assert(!c && *c.error() == 5);
    c = std::move(b);
    assert(c);
    a = std::move(c);
    assert(a);
    expected<void,std::string> s, f(unexpect,"err"), g(unexpect,"other");
    s = f;
    assert(!s && s.error() == "err");
    s = g;
    assert(!s && s.error() == "other");
    s.swap(f);
    assert(s.error() == "err" && f.error() == "other");
    expected<void,std::string> success;
    f = success;
    assert(f);
    std::string fallback("fallback");
    assert(f.error_or(fallback) == "fallback" && fallback == "fallback");
}

#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
template<class F>
void throws(F f)
{
    bool caught = false;
    try { f(); }
    catch (const std::runtime_error&) { caught = true; }
    assert(caught);
}

TEST_CASE("jsoncons::expected exceptions tests")
{
    // Both directions, including rollback with the old member as backup.
    {
        expected<risky,safe> x(unexpect, 10), y(in_place, 20);
        risky::fail_copy = true;
        throws([&] { x = y; });
        assert(!x && x.error().n == 10 && y && y->n == 20);
        risky::fail_copy = false;
        risky::fail_move = true;
        throws([&] { x = std::move(y); });
        assert(!x && x.error().n == 10 && y && y->n == 20);
        throws([&] { swap(x,y); });
        assert(!x && x.error().n == 10 && y && y->n == 20);
        risky::fail_move = false;
        swap(x,y);
        assert(x && x->n == 20 && !y && y.error().n == 10);
        safe::fail_copy = true; // temporary strategy: old member never touched
        throws([&] { x = y; });
        assert(x && x->n == 20 && !y && y.error().n == 10);
        safe::fail_copy = false;
        x = y;
        assert(!x && x.error().n == 10);
    }
    assert(safe::alive == 0 && risky::alive == 0);
    {
        expected<safe,risky> x(in_place,10), y(unexpect,20);
        risky::fail_move = true;
        throws([&] { swap(x,y); });
        assert(x && x->n == 10 && !y && y.error().n == 20);
        throws([&] { x = std::move(y); });
        assert(x && x->n == 10 && !y && y.error().n == 20);
        risky::fail_move = false;
        swap(x,y);
        assert(!x && x.error().n == 20 && y && y->n == 10);
        risky::fail_copy = true;
        throws([&] { expected<safe,risky> copy(x); });
        assert(!x && x.error().n == 20);
        risky::fail_copy = false;
        x = y;
        assert(x && x->n == 10);
    }
    assert(safe::alive == 0 && risky::alive == 0);
    {
        expected<void,risky> success, failure(unexpect,55);
        risky::fail_copy = true;
        throws([&] { success = failure; });
        assert(success && !failure && failure.error().n == 55);
        risky::fail_copy = false;
        risky::fail_move = true;
        throws([&] { success = std::move(failure); });
        throws([&] { success.swap(failure); });
        assert(success && !failure && failure.error().n == 55);
        throws([&] { failure.value(); });
        risky::fail_move = false;
        success.swap(failure);
        assert(!success && success.error().n == 55 && failure);
    }
    assert(safe::alive == 0 && risky::alive == 0);
}
#endif
