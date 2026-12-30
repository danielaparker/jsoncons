// Copyright 2013-2026 Daniel Parker
// Distributed under Boost license

#include <jsoncons/json.hpp>
#include <jsoncons/source.hpp>
#include <jsoncons/sink.hpp>
#include <sstream>
#include <vector>
#include <utility>
#include <ctime>
#include <new>
#include "common/mock_stateful_allocator.hpp"
#include <catch/catch.hpp>

TEST_CASE("basic_null_istream tests")
{
    SECTION("test1")
    {
        jsoncons::basic_null_istream<char> is{ jsoncons::basic_null_istream<char>() };
    }
}

TEST_CASE("chars_source tests")
{
    std::string data = "012345678";
    jsoncons::chars_source<char> source(data);

    SECTION("test get and peek")
    {
        char b;

        auto p0 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p0.value == '0');
        CHECK(0 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '0');
        CHECK(1 == source.position());
        auto p1 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p1.value == '1');
        CHECK(1 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '1');
        CHECK(2 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '2');
        CHECK(3 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '3');
        CHECK(4 == source.position());

        auto p4 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p4.value == '4');
        CHECK(4 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '4');
        CHECK(5 == source.position());
        auto p5 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p5.value == '5');
        CHECK(5 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '5');
        CHECK(6 == source.position());
        CHECK(1 == source.read(&b,1));

        CHECK_FALSE(source.eof());
        CHECK(b == '6');
        CHECK(7 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '7');
        CHECK(8 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK(source.eof());
        CHECK(b == '8');
        CHECK(9 == source.position());
        CHECK(0 == source.read(&b,1));
        CHECK(source.eof());
    }

    SECTION("read_chunk")
    {
        auto s = source.read_chunk();
        CHECK(source.eof());
        CHECK(9 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()));
        CHECK(9 == source.position());
    }
}

TEST_CASE("byte_source tests")
{
    std::string data = "012345678";
    jsoncons::bytes_source source(data);

    SECTION("test get and peek")
    {
        uint8_t b;

        auto p0 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p0.value == '0');
        CHECK(0 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '0');
        CHECK(1 == source.position());
        auto p1 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p1.value == '1');
        CHECK(1 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '1');
        CHECK(2 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '2');
        CHECK(3 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '3');
        CHECK(4 == source.position());

        auto p4 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p4.value == '4');
        CHECK(4 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '4');
        CHECK(5 == source.position());
        auto p5 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p5.value == '5');
        CHECK(5 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '5');
        CHECK(6 == source.position());
        CHECK(1 == source.read(&b,1));

        CHECK_FALSE(source.eof());
        CHECK(b == '6');
        CHECK(7 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '7');
        CHECK(8 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK(source.eof());
        CHECK(b == '8');
        CHECK(9 == source.position());
        CHECK(0 == source.read(&b,1));
        CHECK(source.eof());
    }

    SECTION("read_chunk")
    {
        auto s = source.read_chunk();
        CHECK(source.eof());
        CHECK(9 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()));
        CHECK(9 == source.position());
    }
}

TEST_CASE("stream_source tests")
{
    std::string data = "012345678";
    std::istringstream is(data);
    jsoncons::stream_source<char> source(is);

    SECTION("test get and peek")
    {
        char b;

        auto p0 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p0.value == '0');
        CHECK(0 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '0');
        CHECK(1 == source.position());
        auto p1 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p1.value == '1');
        CHECK(1 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '1');
        CHECK(2 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '2');
        CHECK(3 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '3');
        CHECK(4 == source.position());

        auto p4 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p4.value == '4');
        CHECK(4 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '4');
        CHECK(5 == source.position());
        auto p5 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p5.value == '5');
        CHECK(5 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '5');
        CHECK(6 == source.position());
        CHECK(1 == source.read(&b,1));

        CHECK_FALSE(source.eof());
        CHECK(b == '6');
        CHECK(7 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '7');
        CHECK(8 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK(source.eof());
        CHECK(b == '8');
        CHECK(9 == source.position());
        CHECK(0 == source.read(&b,1));
        CHECK(source.eof());
    }
}

TEST_CASE("stream_source with non-propagating allocator tests")
{
    using source_type = jsoncons::stream_source<char,non_propagating_allocator<char>>;

    std::string data = "012345678";
    std::istringstream is(data);

    non_propagating_allocator<char> alloc(1);

    SECTION("move constructor")
    {
        char b{};

        source_type source(is, alloc);
        CHECK(source_type::default_max_chunk_size == source.chunk_size());
        CHECK(0 == source.remaining());
        CHECK(1 == source.read(&b, 1));

        source_type source2(std::move(source));
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());

        CHECK(1 == source2.position());
    }

    SECTION("move assignment")
    {
        char b{};

        source_type source(is, alloc);
        CHECK(source_type::default_max_chunk_size == source.chunk_size());
        CHECK(0 == source.remaining());
        CHECK(1 == source.read(&b, 1));

        source_type source2(alloc);
        source2 = std::move(source);
        // The moved-from source is left empty, as with the propagating
        // allocator path; it no longer shares the stream or the chunk.
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());
        CHECK(source.peek().eof);

        CHECK(1 == source2.position());
    }
}

TEST_CASE("stream_source with propagating allocator tests")
{
    using source_type = jsoncons::stream_source<char, propagating_allocator<char>>;

    std::string data = "012345678";
    std::istringstream is(data);

    propagating_allocator<char> alloc(1);

    SECTION("move constructor test")
    {
        char b{};

        source_type source(is, alloc);
        CHECK(source_type::default_max_chunk_size == source.chunk_size());
        CHECK(0 == source.remaining());
        CHECK(1 == source.read(&b, 1));

        source_type source2(std::move(source));
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());

        CHECK(1 == source2.position());
    }

    SECTION("move assignment")
    {
        char b{};

        source_type source(is, alloc);
        CHECK(source_type::default_max_chunk_size == source.chunk_size());
        CHECK(0 == source.remaining());
        CHECK(1 == source.read(&b, 1));

        source_type source2(alloc);
        source2 = std::move(source);
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());

        CHECK(1 == source2.position());
    }
}

TEST_CASE("wide stream source tests")
{
    std::wstring data = L"012345678";
    std::wistringstream is(data);
    jsoncons::stream_source<wchar_t> source(is);
}

TEST_CASE("binary_stream_source tests")
{
    std::string data = "012345678";
    std::istringstream is(data);
    jsoncons::binary_stream_source source(is,4);

    SECTION("get and peek")
    {
        uint8_t b;

        auto p0 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p0.value == '0');
        CHECK(0 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '0');
        CHECK(1 == source.position());
        auto p1 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p1.value == '1');
        CHECK(1 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '1');
        CHECK(2 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '2');
        CHECK(3 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '3');
        CHECK(4 == source.position());

        auto p4 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p4.value == '4');
        CHECK(4 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '4');
        CHECK(5 == source.position());
        auto p5 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p5.value == '5');
        CHECK(5 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '5');
        CHECK(6 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '6');
        CHECK(7 == source.position());
        CHECK(1 == source.read(&b,1));
        CHECK_FALSE(source.eof());
        CHECK(b == '7');
        CHECK(8 == source.position());

        jsoncons::binary_stream_source source2(std::move(source));
        CHECK(1 == source2.read(&b,1));
        CHECK(source2.eof());
        CHECK(b == '8');
        CHECK(9 == source2.position());
        CHECK(0 == source2.read(&b,1));
        CHECK(source2.eof());
    }

    SECTION("ignore")
    {
        source.ignore(1);
        CHECK_FALSE(source.eof());
        CHECK(1 == source.position());
        auto p1 = source.peek();
        CHECK_FALSE(source.eof());
        CHECK(p1.value == '1');
        CHECK(1 == source.position());
        source.ignore(7);
        CHECK_FALSE(source.eof());
        CHECK(8 == source.position());
        source.ignore(2);
        CHECK(source.eof());
        CHECK(9 == source.position());
    }

    SECTION("read 1, read1")
    {
        std::vector<uint8_t> v(10);
        std::vector<uint8_t> expected = {'0','1','2','3','4','5','6','7','8'};

        std::size_t len = source.read(v.data(),1);
        CHECK_FALSE(source.eof());
        CHECK(1 == len);
        CHECK(std::equal(expected.begin(),expected.begin()+1,v.begin()));
        CHECK(1 == source.position());

        len = source.read(v.data(),1);
        CHECK_FALSE(source.eof());
        CHECK(1 == len);
        CHECK(std::equal(expected.begin()+1,expected.begin()+2,v.begin()));
        CHECK(2 == source.position());
    }

    SECTION("read 3, read 4, read 3")
    {
        std::vector<uint8_t> v(10);
        std::vector<uint8_t> expected = {'0','1','2','3','4','5','6','7','8'};

        std::size_t len = source.read(v.data(),3);
        CHECK_FALSE(source.eof());
        CHECK(3 == len);
        CHECK(std::equal(expected.begin(),expected.begin()+3,v.begin()));
        CHECK(3 == source.position());

        len = source.read(v.data(),4);
        CHECK_FALSE(source.eof());
        CHECK(4 == len);
        CHECK(std::equal(expected.begin()+3,expected.begin()+7,v.begin()));
        CHECK(7 == source.position());

        len = source.read(v.data(),3);
        CHECK(source.eof());
        CHECK(2 == len);
        CHECK(std::equal(expected.begin()+7,expected.begin()+9,v.begin()));
        CHECK(9 == source.position());
    }

    SECTION("read 9")
    {
        std::vector<uint8_t> v(10);
        std::vector<uint8_t> expected = {'0','1','2','3','4','5','6','7','8'};

        std::size_t len = source.read(v.data(),9);
        CHECK_FALSE(source.eof());
        CHECK(9 == len);
        CHECK(std::equal(expected.begin(),expected.end(),v.begin()));
        CHECK(9 == source.position());
    }

    SECTION("read 10")
    {
        std::vector<uint8_t> v(10);
        std::vector<uint8_t> expected = { '0','1','2','3','4','5','6','7','8'};

        std::size_t len = source.read(v.data(), 10);
        CHECK(source.eof());
        CHECK(9 == len);
        CHECK(std::equal(expected.begin(), expected.end(), v.begin()));
        CHECK(9 == source.position());
    }

    SECTION("read_chunk")
    {
        auto s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()));
        CHECK(4 == source.position());

        s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+4));
        CHECK(8 == source.position());

        s = source.read_chunk();
        CHECK(source.eof());
        CHECK(1 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+8));
        CHECK(9 == source.position());
    }
}

TEST_CASE("random access iterator iterator_stream source tests")
{
    std::string data = "012345678";
    jsoncons::iterator_source<std::string::iterator> source(data.begin(), data.end(), 4);

    SECTION("read 3")
    {
        std::vector<char> v(3);
        source.read(v.data(), 3);
        CHECK_FALSE(source.eof());
        CHECK(std::equal(v.begin(), v.begin()+3, data.begin()));
        CHECK(3 == source.position());
    }

    SECTION("read_chunk")
    {
        auto s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()));
        CHECK(4 == source.position());

        s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+4));
        CHECK(8 == source.position());

        s = source.read_chunk();
        CHECK(source.eof());
        CHECK(1 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+8));
        CHECK(9 == source.position());
    }
}

TEST_CASE("forward iterator iterator_stream source tests")
{
    std::string data = "012345678";
    std::istringstream is(data);
    std::istream_iterator<char> iter(is);
    jsoncons::iterator_source<std::istream_iterator<char>> source(iter, std::istream_iterator<char>(), 4);

    SECTION("read 3")
    {
        std::vector<char> v(3);
        source.read(v.data(), 3);
        CHECK_FALSE(source.eof());
        CHECK(std::equal(v.begin(), v.begin()+3, data.begin()));
        CHECK(3 == source.position());
    }

    SECTION("read_chunk")
    {
        auto s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()));
        CHECK(4 == source.position());

        s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+4));
        CHECK(8 == source.position());

        s = source.read_chunk();
        CHECK(source.eof());
        CHECK(1 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+8));
        CHECK(9 == source.position());
    }
}

TEST_CASE("binary_iterator_stream source tests")
{
    std::vector<uint8_t> data = { 0,1,2,3,4,5,6,7,8 };
    jsoncons::iterator_source<std::vector<uint8_t>::iterator> source(data.begin(), data.end(), 4);

    SECTION("read 3")
    {
        std::vector<uint8_t> v(3);
        source.read(v.data(), 3);
        CHECK_FALSE(source.eof());
        CHECK(std::equal(v.begin(), v.begin()+3, data.begin()));
        CHECK(3 == source.position());
    }

    SECTION("read_chunk")
    {
        auto s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()));
        CHECK(4 == source.position());

        s = source.read_chunk();
        CHECK_FALSE(source.eof());
        CHECK(4 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+4));
        CHECK(8 == source.position());

        s = source.read_chunk();
        CHECK(source.eof());
        CHECK(1 == s.size());
        CHECK(std::equal(s.begin(), s.end(), data.begin()+8));
        CHECK(9 == source.position());
    }
}

TEST_CASE("stream_source::read_span tests")
{
    std::string data = "0123456789abcde";
    std::istringstream is(data);
    jsoncons::stream_source<char> source(is,4);

    SECTION("read 4, then 1, then 5")
    {
        std::string buffer;
        auto sp = source.read_span(4, buffer);
        CHECK(jsoncons::string_view(sp.data(),sp.size()) == data.substr(0, 4));
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(4 == source.position());

        sp = source.read_span(1, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data.substr(4, 1));
        CHECK(buffer.empty());
        CHECK(3 == source.remaining());
        CHECK(5 == source.position());

        sp = source.read_span(6, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data.substr(5, 6));
        CHECK(6 == buffer.size());
        CHECK(1 == source.remaining());
        CHECK(11 == source.position());
    }

    SECTION("read 15")
    {
        std::string buffer;
        auto sp = source.read_span(15, buffer);
        CHECK(jsoncons::string_view(sp.data(),sp.size()) == data);
        CHECK(15 == buffer.size());
        CHECK(0 == source.remaining());
        CHECK(source.position() == 15);
    }

    SECTION("read 16")
    {
        std::string buffer;
        auto sp = source.read_span(16, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data);
        CHECK(15 == buffer.size());
        CHECK(0 == source.remaining());
        CHECK(source.position() == 15);
    }
}

TEST_CASE("chars_source::read_span tests")
{
    std::string data = "0123456789abcde";
    jsoncons::chars_source<char> source(data);

    SECTION("read 4, then 1, then 5")
    {
        std::string buffer;
        auto sp = source.read_span(4, buffer);
        CHECK(jsoncons::string_view(sp.data(),sp.size()) == data.substr(0, 4));
        CHECK(buffer.empty());
        CHECK(11 == source.remaining());
        CHECK(4 == source.position());

        sp = source.read_span(1, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data.substr(4, 1));
        CHECK(buffer.empty());
        CHECK(10 == source.remaining());
        CHECK(5 == source.position());

        sp = source.read_span(6, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data.substr(5, 6));
        CHECK(buffer.empty());
        CHECK(4 == source.remaining());
        CHECK(11 == source.position());
    }

    SECTION("read 15")
    {
        std::string buffer;
        auto sp = source.read_span(15, buffer);
        CHECK(jsoncons::string_view(sp.data(),sp.size()) == data);
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(source.position() == 15);
    }

    SECTION("read 16")
    {
        std::string buffer;
        auto sp = source.read_span(16, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data);
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(source.position() == 15);
    }
}

TEST_CASE("iterator_source::read_span tests")
{
    std::string data = "0123456789abcde";
    jsoncons::iterator_source<std::string::iterator> source(data.begin(), data.end());

    SECTION("read 4, then 1, then 5")
    {
        std::string buffer;
        auto sp = source.read_span(4, buffer);
        CHECK(jsoncons::string_view(sp.data(),sp.size()) == data.substr(0, 4));
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(4 == source.position());

        sp = source.read_span(1, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data.substr(4, 1));
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(5 == source.position());

        sp = source.read_span(6, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data.substr(5, 6));
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(11 == source.position());
    }

    SECTION("read 15")
    {
        std::string buffer;
        auto sp = source.read_span(15, buffer);
        CHECK(jsoncons::string_view(sp.data(),sp.size()) == data);
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(source.position() == 15);
    }

    SECTION("read 16")
    {
        std::string buffer;
        auto sp = source.read_span(16, buffer);
        CHECK(jsoncons::string_view(sp.data(), sp.size()) == data);
        CHECK(buffer.empty());
        CHECK(0 == source.remaining());
        CHECK(source.position() == 15);
    }
}

TEST_CASE("bytes_source read from empty input")
{
    std::vector<uint8_t> data;
    jsoncons::bytes_source source(data);

    uint8_t b = 0;
    CHECK(0 == source.read(&b, 1));
    CHECK(source.eof());
}

TEST_CASE("stream_source move semantics tests (issue 878)")
{
    SECTION("allocator-extended move constructor, equal allocator")
    {
        using source_type = jsoncons::stream_source<char, propagating_allocator<char>>;
        std::istringstream is("hello world hello world");
        propagating_allocator<char> alloc(1);
        source_type source(is, 8, alloc);
        source_type source2(std::move(source), alloc);
        CHECK('h' == source2.peek().value);
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());
        CHECK(0 == source.remaining());
        CHECK(0 == source.position());
        CHECK(source.peek().eof);
        char buffer[8];
        CHECK(0 == source.read(buffer, 8));
    }

    SECTION("allocator-extended move constructor, unequal allocator")
    {
        using source_type = jsoncons::stream_source<char, propagating_allocator<char>>;
        std::istringstream is("0123456789abcdef");
        source_type source(is, 16, propagating_allocator<char>(1));
        char b{};
        CHECK(1 == source.read(&b, 1));
        source_type source2(std::move(source), propagating_allocator<char>(2));
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());
        CHECK(source.peek().eof);
        char buffer[16]{};
        CHECK(15 == source2.read(buffer, 15));
        CHECK(std::string(buffer, 15) == "123456789abcdef");
    }

    SECTION("move assignment, non-propagating allocator, empty source")
    {
        using source_type = jsoncons::stream_source<char, non_propagating_allocator<char>>;
        std::istringstream is("0123456789abcdef");
        source_type destination(is, 16, non_propagating_allocator<char>(1));
        char b{};
        CHECK(1 == destination.read(&b, 1));
        {
            source_type source(non_propagating_allocator<char>(2));
            destination = std::move(source);
            CHECK(nullptr == source.buffer());
            CHECK(source.peek().eof);
        }
        CHECK(destination.peek().eof);
        char buffer[8];
        CHECK(0 == destination.read(buffer, 8));
    }

    SECTION("move assignment, non-propagating allocator, unread bytes kept")
    {
        using source_type = jsoncons::stream_source<char, non_propagating_allocator<char>>;
        std::istringstream is1("0123456789abcdef");
        std::istringstream is2("ABCDEFGHIJKLMNOP");
        source_type destination(is1, 16, non_propagating_allocator<char>(1));
        source_type source(is2, 16, non_propagating_allocator<char>(2));
        char b{};
        CHECK(1 == destination.read(&b, 1));
        CHECK(1 == source.read(&b, 1));
        destination = std::move(source);
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());
        CHECK(source.peek().eof);
        char buffer[16]{};
        CHECK(15 == destination.read(buffer, 15));
        CHECK(std::string(buffer, 15) == "BCDEFGHIJKLMNOP");
        CHECK(16 == destination.position());
    }

    SECTION("move assignment, propagating allocator")
    {
        using source_type = jsoncons::stream_source<char, propagating_allocator<char>>;
        std::istringstream is1("0123456789abcdef");
        std::istringstream is2("ABCDEFGHIJKLMNOP");
        source_type destination(is1, 16, propagating_allocator<char>(1));
        source_type source(is2, 16, propagating_allocator<char>(2));
        char b{};
        CHECK(1 == destination.read(&b, 1));
        CHECK(1 == source.read(&b, 1));
        destination = std::move(source);
        CHECK(nullptr == source.buffer());
        CHECK(0 == source.chunk_size());
        CHECK(source.peek().eof);
        char buffer[16]{};
        CHECK(15 == destination.read(buffer, 15));
        CHECK(std::string(buffer, 15) == "BCDEFGHIJKLMNOP");
    }

    SECTION("self move assignment")
    {
        using source_type = jsoncons::stream_source<char, non_propagating_allocator<char>>;
        std::istringstream is("0123456789abcdef");
        source_type source(is, 16, non_propagating_allocator<char>(1));
        char b{};
        CHECK(1 == source.read(&b, 1));
        source_type& alias = source;
        source = std::move(alias);
        char buffer[16]{};
        CHECK(15 == source.read(buffer, 15));
        CHECK(std::string(buffer, 15) == "123456789abcdef");
    }
}

TEST_CASE("stream_sink move semantics tests (issue 878)")
{
    SECTION("move constructor, receiver destroyed before donor")
    {
        std::ostringstream os;
        jsoncons::stream_sink<char> donor(os, 32);
        donor.append("hello", 5);
        {
            jsoncons::stream_sink<char> receiver(std::move(donor));
            receiver.append("!", 1);
        }
        CHECK(os.str() == "hello!");
        // The moved-from donor must not write again or touch freed memory.
        donor.append("x", 1);
        donor.push_back('y');
        donor.flush();
        CHECK(os.str() == "hello!");
    }

    SECTION("move assignment flushes the destination first")
    {
        std::ostringstream os1;
        std::ostringstream os2;
        jsoncons::stream_sink<char> donor(os2, 32);
        donor.append("hello", 5);
        {
            jsoncons::stream_sink<char> receiver(os1, 32);
            receiver.append("old", 3);
            receiver = std::move(donor);
            receiver.append("!", 1);
        }
        CHECK(os1.str() == "old");
        CHECK(os2.str() == "hello!");
        donor.flush();
        CHECK(os2.str() == "hello!");
    }

    SECTION("self move assignment")
    {
        std::ostringstream os;
        jsoncons::stream_sink<char> sink(os, 32);
        sink.append("abc", 3);
        jsoncons::stream_sink<char>& alias = sink;
        sink = std::move(alias);
        sink.append("d", 1);
        sink.flush();
        CHECK(os.str() == "abcd");
    }
}

TEST_CASE("binary_stream_sink move semantics tests (issue 878)")
{
    const uint8_t hello[5] = {'h', 'e', 'l', 'l', 'o'};

    SECTION("move constructor, receiver destroyed before donor")
    {
        std::ostringstream os;
        jsoncons::binary_stream_sink donor(os, 32);
        donor.append(hello, 5);
        {
            jsoncons::binary_stream_sink receiver(std::move(donor));
            receiver.push_back('!');
        }
        CHECK(os.str() == "hello!");
        donor.push_back('x');
        donor.flush();
        CHECK(os.str() == "hello!");
    }

    SECTION("move assignment flushes the destination first")
    {
        std::ostringstream os1;
        std::ostringstream os2;
        jsoncons::binary_stream_sink donor(os2, 32);
        donor.append(hello, 5);
        {
            jsoncons::binary_stream_sink receiver(os1, 32);
            receiver.append(hello, 3);
            receiver = std::move(donor);
            receiver.push_back('!');
        }
        CHECK(os1.str() == "hel");
        CHECK(os2.str() == "hello!");
        donor.flush();
        CHECK(os2.str() == "hello!");
    }

    SECTION("self move assignment")
    {
        std::ostringstream os;
        jsoncons::binary_stream_sink sink(os, 32);
        sink.append(hello, 3);
        jsoncons::binary_stream_sink& alias = sink;
        sink = std::move(alias);
        sink.push_back('d');
        sink.flush();
        CHECK(os.str() == "held");
    }
}
