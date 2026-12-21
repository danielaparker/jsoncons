#include <jsoncons/nonstd/expected.hpp>
#include <string>
#include <iostream>
#include <vector>
#include <catch/catch.hpp>

using jsoncons::nonstd::expected;
using jsoncons::nonstd::unexpect;
using jsoncons::nonstd::in_place;

enum class bignum_errc { ok, bad };
typedef expected<int,bignum_errc> scalar_result;
typedef expected<void,bignum_errc> void_result;
static_assert(std::is_trivially_destructible<scalar_result>::value, "scalar destructor");
static_assert(std::is_trivially_copy_constructible<scalar_result>::value, "scalar copy");
static_assert(std::is_trivially_move_constructible<scalar_result>::value, "scalar move");
static_assert(std::is_trivially_destructible<void_result>::value, "void destructor");
static_assert(std::is_trivially_copy_constructible<void_result>::value, "void copy");
static_assert(std::is_trivially_move_constructible<void_result>::value, "void move");
static_assert(std::is_trivially_copy_constructible<expected<const int,bignum_errc>>::value, "");
static_assert(std::is_trivially_move_constructible<expected<const int,bignum_errc>>::value, "");
static_assert(!std::is_trivially_destructible<expected<std::string,bignum_errc>>::value, "");
static_assert(!std::is_trivially_copy_constructible<expected<std::string,bignum_errc>>::value, "");
static_assert(!std::is_trivially_move_constructible<expected<std::string,bignum_errc>>::value, "");

// Independently nontrivial copy and move, with trivial destruction.
struct custom_copy {
    int n;
    explicit custom_copy(int x): n(x) {}
    custom_copy(const custom_copy& x) noexcept : n(x.n + 1) {}
    custom_copy(custom_copy&&) = default;
};
struct custom_move {
    int n;
    explicit custom_move(int x): n(x) {}
    custom_move(const custom_move&) = default;
    custom_move(custom_move&& x) noexcept : n(x.n + 1) { x.n = -1; }
};
static_assert(std::is_trivially_destructible<expected<custom_copy,int>>::value, "");
static_assert(!std::is_trivially_copy_constructible<expected<custom_copy,int>>::value, "");
static_assert(std::is_trivially_move_constructible<expected<custom_copy,int>>::value, "");
static_assert(std::is_trivially_destructible<expected<custom_move,int>>::value, "");
static_assert(std::is_trivially_copy_constructible<expected<custom_move,int>>::value, "");
static_assert(!std::is_trivially_move_constructible<expected<custom_move,int>>::value, "");
static_assert(std::is_trivially_move_constructible<expected<void,custom_copy>>::value, "");
static_assert(std::is_trivially_copy_constructible<expected<void,custom_move>>::value, "");

// Constructor traits must be accurate for move-only and immovable types.
struct copy_only { copy_only() = default; copy_only(const copy_only&) = default; copy_only(copy_only&&) = delete; };
struct trivial_move_only { trivial_move_only() = default; trivial_move_only(const trivial_move_only&) = delete; trivial_move_only(trivial_move_only&&) = default; };
struct immovable { immovable() = default; immovable(const immovable&) = delete; immovable(immovable&&) = delete; };
static_assert(!std::is_copy_constructible<expected<std::unique_ptr<int>,int>>::value, "");
static_assert(std::is_move_constructible<expected<std::unique_ptr<int>,int>>::value, "");
static_assert(std::is_nothrow_move_constructible<expected<std::unique_ptr<int>,int>>::value, "");
static_assert(!std::is_copy_constructible<expected<void,std::unique_ptr<int>>>::value, "");
static_assert(std::is_move_constructible<expected<void,std::unique_ptr<int>>>::value, "");
static_assert(std::is_copy_constructible<expected<copy_only,int>>::value, "");
static_assert(!std::is_copy_constructible<expected<immovable,int>>::value, "");
static_assert(!std::is_move_constructible<expected<immovable,int>>::value, "");
static_assert(std::is_move_constructible<expected<copy_only,int>>::value, "");
static_assert(!std::is_copy_constructible<expected<trivial_move_only,int>>::value, "");
static_assert(std::is_trivially_move_constructible<expected<trivial_move_only,int>>::value, "");
static_assert(std::is_nothrow_copy_constructible<scalar_result>::value, "");
static_assert(std::is_nothrow_move_constructible<scalar_result>::value, "");

// Count live value/error objects; fail construction before the new object is live.
struct tracked {
    static int live;
    static bool fail_copy;
    static bool fail_move;
    int n;
    explicit tracked(int x): n(x) { ++live; }
    tracked(const tracked& x): n(x.n) {
        if (fail_copy) throw std::runtime_error("copy");
        ++live;
    }
    tracked(tracked&& x): n(x.n) {
        if (fail_move) throw std::runtime_error("move");
        x.n = -1;
        ++live;
    }
    tracked& operator=(const tracked& x) { n=x.n; return *this; }
    tracked& operator=(tracked&& x) { n=x.n; x.n=-1; return *this; }
    ~tracked() noexcept { assert(live > 0); --live; }
};
int tracked::live=0;
bool tracked::fail_copy=false;
bool tracked::fail_move=false;

template<class F> void must_throw(F f) {
    bool threw=false;
    try { f(); } catch (const std::runtime_error&) { threw=true; }
    assert(threw);
    (threw);
}

TEST_CASE("jsoncons::nonstd::expected triviality tests")
{
    scalar_result ok(42), bad(unexpect,bignum_errc::bad);
    scalar_result copy(ok), error_copy(bad);
    scalar_result move(std::move(copy)), error_move(std::move(error_copy));
    assert(move && *move == 42 && !error_move && error_move.error() == bignum_errc::bad);
    move.swap(error_move);
    assert(!move && error_move && *error_move == 42);
    move=7; assert(move && *move == 7);
    move=bad; assert(!move && move.error()==bignum_errc::bad);
    void_result v, e(unexpect,bignum_errc::bad);
    void_result vc(v), ec(e), vm(std::move(vc)), em(std::move(ec));
    assert(vm && !em && em.error()==bignum_errc::bad);
    vm.swap(em); assert(!vm && em);
    vm=em; assert(vm);
    vm=e; assert(!vm);
    expected<const int,int> cv(17), cv_copy(cv);
    REQUIRE(*cv_copy==17);

    expected<custom_copy,int> cc(in_place,1);
    expected<custom_copy,int> cc2(cc), cc3(std::move(cc2));
    assert(cc3->n==2);
    expected<custom_move,int> cm(in_place,1);
    expected<custom_move,int> cm2(cm), cm3(std::move(cm2));
    assert(cm3->n==2 && cm2->n==-1);
    expected<custom_move,int> cm_err(unexpect,5);
    expected<custom_move,int> cm_err2(std::move(cm_err));
    assert(!cm_err2 && cm_err2.error()==5);
    expected<copy_only,int> co(in_place);
    expected<copy_only,int> co2(co);
    expected<copy_only,int> co3(std::move(co2));
    assert(co3);
    expected<trivial_move_only,int> tmo(in_place);
    expected<trivial_move_only,int> tmo2(std::move(tmo));
    assert(tmo2);
    expected<const std::string,int> cs(in_place, "a constant string");
    expected<const std::string,int> cs_copy(cs), cs_move(std::move(cs_copy));
    assert(*cs_move == "a constant string");
    expected<immovable,int> im(in_place);
    assert(im);
    expected<std::unique_ptr<int>,int> ptr(in_place,new int(3));
    expected<std::unique_ptr<int>,int> ptr2(std::move(ptr));
    assert(**ptr2==3 && !*ptr);
    expected<void,std::unique_ptr<int>> vp(unexpect,new int(4));
    expected<void,std::unique_ptr<int>> vp2(std::move(vp));
    assert(!vp2 && *vp2.error()==4);

    // Nontrivial success construction, including exceptions.
    {
        expected<tracked,int> a(in_place,9);
        assert(tracked::live==1);
        tracked::fail_copy=true;
        must_throw([&]{ expected<tracked,int> a2(a); (void)a2; });
        assert(tracked::live==1 && a->n==9);
        tracked::fail_copy=false;
        tracked::fail_move=true;
        must_throw([&]{ expected<tracked,int> a2(std::move(a)); (void)a2; });
        assert(tracked::live==1 && a->n==9);
        expected<tracked,int> b(unexpect,2);
        must_throw([&]{ a.swap(b); });
        assert(a && a->n==9 && !b && b.error()==2 && tracked::live==1);
        tracked::fail_move=false;
        a.swap(b);
        assert(!a && a.error()==2 && b && b->n==9 && tracked::live==1);
        tracked::fail_copy=true;
        must_throw([&]{ a=b; });
        assert(!a && a.error()==2 && tracked::live==1);
        tracked::fail_copy=false;
        a=b; assert(a && a->n==9 && tracked::live==2);
        a=expected<tracked,int>(unexpect,3);
        assert(!a && tracked::live==1);
    }
    assert(tracked::live==0);
    // Nontrivial error, including exceptions during construction.
    {
        expected<int,tracked> a(unexpect,9);
        tracked::fail_copy=true;
        must_throw([&]{ expected<int,tracked> a2(a); (void)a2; });
        assert(tracked::live==1 && a.error().n==9);
        tracked::fail_copy=false;
        tracked::fail_move=true;
        must_throw([&]{ expected<int,tracked> a2(std::move(a)); (void)a2; });
        assert(tracked::live==1 && a.error().n==9);
        expected<int,tracked> b(2);
        must_throw([&]{ a.swap(b); });
        assert(!a && a.error().n==9 && b && *b==2 && tracked::live==1);
        tracked::fail_move=false;
        a.swap(b); assert(a && *a==2 && !b && tracked::live==1);
    }
    assert(tracked::live==0);
    // void success marker must be restored on failed error construction.
    {
        expected<void,tracked> a, b(unexpect,15);
        tracked::fail_copy=true;
        must_throw([&]{ expected<void,tracked> b2(b); (void)b2; });
        must_throw([&]{ a=b; });
        assert(a && !b && b.error().n==15 && tracked::live==1);
        tracked::fail_copy=false;
        tracked::fail_move=true;
        must_throw([&]{ expected<void,tracked> b2(std::move(b)); (void)b2; });
        must_throw([&]{ a=std::move(b); });
        must_throw([&]{ a.swap(b); });
        assert(a && !b && b.error().n==15 && tracked::live==1);
        tracked::fail_move=false;
        expected<void,tracked> bcopy(b);
        assert(!bcopy && bcopy.error().n==15 && tracked::live==2);
        expected<void,tracked> bmove(std::move(bcopy));
        assert(!bmove && bmove.error().n==15 && tracked::live==3);
        a.swap(b); assert(!a && b && a.error().n==15 && tracked::live==3);
        a=b; assert(a && tracked::live==2);
    }
    assert(tracked::live==0);
    // A value of type bool is distinct from the result's engagement.
    expected<bool,int> false_value(false);
    assert(false_value && !*false_value);
    must_throw([&]{ bad.value(); });
    std::cout << "passed traits and lifetime tests; scalar_result size=" << sizeof(scalar_result) << '\n';
}
