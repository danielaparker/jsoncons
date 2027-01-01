// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <jsoncons/json_encoder.hpp>
#include <jsoncons/json_reader.hpp>
#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <catch/catch.hpp>

using namespace jsoncons;

TEST_CASE("test_object_at")
{
    jsoncons::json a;
    REQUIRE_THROWS_AS(a.at("key1"), std::out_of_range);
    REQUIRE_THROWS_AS(static_cast<const jsoncons::json&>(a).at("key1"), std::out_of_range);

    a["key1"] = "value1";
    REQUIRE_THROWS_AS(a.at("key2"), std::out_of_range);
    REQUIRE_THROWS_AS(static_cast<const jsoncons::json&>(a).at("key2"), std::out_of_range);

    jsoncons::json b(jsoncons::json_array_arg);
    REQUIRE_THROWS_AS(b.at("key1"), std::runtime_error);
    REQUIRE_THROWS_AS(static_cast<const jsoncons::json&>(b).at("key1"), std::runtime_error);
}

TEST_CASE("test_object_find")
{
    jsoncons::json b(jsoncons::json_array_arg);
    b.resize(3);
    REQUIRE_THROWS_AS(b.find("key1"), std::runtime_error);
    REQUIRE_THROWS_AS(static_cast<const jsoncons::json&>(b).find("key1"), std::runtime_error);
    REQUIRE_THROWS_AS(b.find(std::string("key1")), std::runtime_error);
    REQUIRE_THROWS_AS(static_cast<const jsoncons::json&>(b).find(std::string("key1")), std::runtime_error);
}

TEST_CASE("test_array_at")
{
    jsoncons::json a(jsoncons::json_array_arg);
    REQUIRE_THROWS_AS(a.at(0), std::out_of_range);
    REQUIRE_THROWS_AS(static_cast<const jsoncons::json&>(a).at(0), std::out_of_range);

    a.resize(3);
    REQUIRE_THROWS_AS(a.at(3), std::out_of_range);
    REQUIRE_THROWS_AS(static_cast<const jsoncons::json&>(a).at(3), std::out_of_range);
}

TEST_CASE("test_object_set")
{
    jsoncons::json b(jsoncons::json_array_arg);
    b.resize(3);
    REQUIRE_THROWS_AS(b.insert_or_assign("key1","value1"), std::runtime_error);
}

TEST_CASE("test json object missing key")
{
    jsoncons::json b;
    b["key1"] = "value1";
    REQUIRE_THROWS_AS(b.push_back(0), std::domain_error);
}

TEST_CASE("test const json object missing key")
{
    const json b{};
    REQUIRE_NOTHROW(b["key1"].as<std::string>());
    REQUIRE_THROWS_AS(b.at("key1").as<std::string>(), std::out_of_range);
}

namespace {

int& decoder_alloc_countdown() noexcept
{
    static int countdown = -1;
    return countdown;
}

struct decoder_alloc_countdown_guard
{
    explicit decoder_alloc_countdown_guard(int value) noexcept
    {
        decoder_alloc_countdown() = value;
    }

    ~decoder_alloc_countdown_guard() noexcept
    {
        decoder_alloc_countdown() = -1;
    }
};

template <typename T>
class decoder_throwing_allocator
{
public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using is_always_equal = std::true_type;

    template <typename U>
    struct rebind
    {
        using other = decoder_throwing_allocator<U>;
    };

    decoder_throwing_allocator() noexcept = default;

    template <typename U>
    decoder_throwing_allocator(const decoder_throwing_allocator<U>&) noexcept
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
        int& cd = decoder_alloc_countdown();
        if (cd == 0)
        {
            cd = -1;
            throw std::bad_alloc();
        }
        if (cd > 0)
        {
            --cd;
        }
        return std::allocator<T>().allocate(n);
    }

    void deallocate(T* ptr, size_type n) noexcept
    {
        std::allocator<T>().deallocate(ptr, n);
    }

    friend bool operator==(const decoder_throwing_allocator&, const decoder_throwing_allocator&) noexcept
    {
        return true;
    }

    friend bool operator!=(const decoder_throwing_allocator&, const decoder_throwing_allocator&) noexcept
    {
        return false;
    }
};

} // namespace

TEST_CASE("json_decoder exception safety on bad_alloc")
{
    using test_json = basic_json<char, sorted_policy, decoder_throwing_allocator<char>>;

    SECTION("visit_begin_object keeps structure_stack_ and item_stack_ synchronized")
    {
        int threw_count = 0;
        for (int cd = 0; cd <= 4; ++cd)
        {
            json_decoder<test_json, decoder_throwing_allocator<char>> decoder;

            decoder.begin_object();
            decoder.key("nested");

            bool threw = false;
            {
                decoder_alloc_countdown_guard guard(cd);
                try
                {
                    decoder.begin_object();
                }
                catch (const std::bad_alloc&)
                {
                    threw = true;
                    ++threw_count;
                }
            }

            if (threw)
            {
                decoder.begin_object();
            }
            decoder.key("x");
            decoder.int64_value(42);
            decoder.end_object();
            decoder.end_object();

            REQUIRE(decoder.is_valid());
            test_json result = decoder.get_result();
            CHECK(result["nested"]["x"].as<int>() == 42);
        }
        CHECK(threw_count >= 2);
    }

    SECTION("visit_begin_array keeps structure_stack_ and item_stack_ synchronized")
    {
        int threw_count = 0;
        for (int cd = 0; cd <= 4; ++cd)
        {
            json_decoder<test_json, decoder_throwing_allocator<char>> decoder;

            decoder.begin_object();
            decoder.key("arr");

            bool threw = false;
            {
                decoder_alloc_countdown_guard guard(cd);
                try
                {
                    decoder.begin_array();
                }
                catch (const std::bad_alloc&)
                {
                    threw = true;
                    ++threw_count;
                }
            }

            if (threw)
            {
                decoder.begin_array();
            }
            decoder.int64_value(7);
            decoder.end_array();
            decoder.end_object();

            REQUIRE(decoder.is_valid());
            test_json result = decoder.get_result();
            REQUIRE(result["arr"].is_array());
            REQUIRE(result["arr"].size() == 1);
            CHECK(result["arr"][0].as<int>() == 7);
        }
        CHECK(threw_count >= 2);
    }
}

