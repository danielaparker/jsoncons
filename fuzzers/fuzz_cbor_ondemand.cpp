#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace cbor = jsoncons::cbor;
using namespace jsoncons::cbor::ondemand;

namespace {

using byte_span = jsoncons::span<const uint8_t>;

void require(bool condition)
{
    if (!condition)
    {
        std::abort();
    }
}

bool same(byte_span a, byte_span b) noexcept
{
    return a.data() == b.data() && a.size() == b.size();
}

// Offset of the head byte after an cbor_item's leading tags and head,
// decoded independently of the library.
std::size_t content_offset(byte_span bytes)
{
    std::size_t pos = 0;
    for (;;)
    {
        require(pos < bytes.size());
        const uint8_t initial = bytes[pos];
        const uint8_t info = initial & 0x1f;
        pos += 1 + (info < 24 || info == 31 ? 0 : (std::size_t(1) << (info - 24)));
        if ((initial >> 5) != 6)
        {
            return pos;
        }
    }
}

void exercise_item(const cbor_item& scanned, int budget);

// Children agree with successive scans of the content region, tile it
// exactly, and are each exactly one cbor_item.
void exercise_children(const cbor_item& parent, int budget)
{
    const byte_span bytes = parent.encoded_bytes();
    const std::size_t offset = content_offset(bytes);
    byte_span rest(bytes.data() + offset, bytes.size() - offset);

    const bool definite_container =
        (parent.major_type() == cbor::cbor_major_type::array || parent.major_type() == cbor::cbor_major_type::map) && !parent.indefinite();
    const bool has_children = definite_container || parent.indefinite();

    std::size_t count = 0;
    for (const cbor_item child : parent.children())
    {
        require(has_children);
        if (parent.indefinite())
        {
            require(!rest.empty() && rest[0] != 0xff);
        }
        auto oracle = read_sequence(rest);
        require(oracle.has_value());
        require(same(child.encoded_bytes(), oracle.value().head.encoded_bytes()));
        require(child.major_type() == oracle.value().head.major_type());
        require(child.argument() == oracle.value().head.argument());
        require(child.indefinite() == oracle.value().head.indefinite());
        if (parent.major_type() == cbor::cbor_major_type::byte_string || parent.major_type() == cbor::cbor_major_type::text_string)
        {
            require(child.major_type() == parent.major_type() && !child.indefinite() && child.tags().empty());
        }
        rest = oracle.value().tail;
        ++count;
        if (budget > 0)
        {
            exercise_item(child, budget - 1);
        }
    }

    if (!has_children)
    {
        require(count == 0 && parent.children().empty());
        return;
    }
    require(parent.children().empty() == (count == 0));
    if (parent.indefinite())
    {
        require(rest.size() == 1 && rest[0] == 0xff);
    }
    else
    {
        require(rest.empty());
        require(count == (parent.major_type() == cbor::cbor_major_type::map ? 2 : 1) * parent.argument());
    }
}

void exercise_item(const cbor_item& scanned, int budget)
{
    const byte_span bytes = scanned.encoded_bytes();
    require(bytes.size() > 0);

    // Self-similarity: an cbor_item's encoding is exactly one cbor_item.
    auto reparsed = read_item(bytes);
    require(reparsed.has_value());
    require(same(reparsed.value().encoded_bytes(), bytes));
    require(reparsed.value().major_type() == scanned.major_type());
    require(reparsed.value().argument() == scanned.argument());
    require(reparsed.value().indefinite() == scanned.indefinite());

    // Tags are present exactly when the encoding starts with one.
    std::size_t tag_count = 0;
    for (uint64_t tag : scanned.tags())
    {
        (void)tag;
        ++tag_count;
    }
    require(scanned.tags().empty() == (tag_count == 0));
    require((bytes[0] >> 5) == 6 ? tag_count > 0 : tag_count == 0);

    // Typed accessors are total over checked items.
    const auto u_result = scanned.get_uint64();
    const auto i_result = scanned.get_int64();
    if (u_result && (*u_result) <= static_cast<uint64_t>((std::numeric_limits<int64_t>::max)()))
    {
        require(i_result && *i_result == static_cast<int64_t>(*u_result));
    }
    auto b_result = scanned.get_bool();
    auto d_result = scanned.get_double();

    // Copies agree with views, and assemble chunked strings from children.
    std::string text_copy;
    const auto text_result = scanned.get_string();
    const auto copy_result = scanned.copy_string(text_copy);
    if (copy_result)
        require(scanned.major_type() == cbor::cbor_major_type::text_string);
    if (text_result)
    {
        require(text_copy == std::string((*text_result).data(), (*text_result).size()));
    }

    std::vector<uint8_t> bytes_copy;
    const auto bytes_view_result = scanned.get_byte_string();
    const auto bytes_copy_result = scanned.get_byte_string();

    if (bytes_copy_result)
    {
        require(scanned.major_type() == cbor::cbor_major_type::byte_string);
    }
    if (bytes_view_result)
    {
        require(bytes_copy_result && bytes_copy.size() == (*bytes_view_result).size() &&
            ((*bytes_view_result).empty() || std::memcmp(bytes_copy.data(), (*bytes_view_result).data(), (*bytes_view_result).size()) == 0));
    }

    if (scanned.indefinite() && (copy_result || bytes_copy_result))
    {
        std::size_t total = 0;
        for (const cbor_item chunk : scanned.children())
        {
            total += static_cast<std::size_t>(chunk.argument());
        }
        require(total == (copy_result ? text_copy.size() : bytes_copy.size()));
    }

    exercise_children(scanned, budget);
}

void exercise_input(byte_span input, int depth)
{
    auto scanned = read_sequence(input, read_options{}.max_nesting_depth(depth));
    auto exact = read_item(input, read_options{}.max_nesting_depth(depth));

    if (scanned.has_value())
    {
        const cbor_item& head = scanned.value().head;
        const byte_span tail = scanned.value().tail;
        require(head.encoded_bytes().data() == input.data());
        require(head.encoded_bytes().size() + tail.size() == input.size());
        require(tail.data() == input.data() + head.encoded_bytes().size());

        require(exact.has_value() == tail.empty());
        if (!exact.has_value())
        {
            require(exact.error().code() == jsoncons::cbor::cbor_errc::trailing_data);
            require(exact.error().position() == head.encoded_bytes().size());
        }
        exercise_item(head, 24);
    }
    else
    {
        require(!exact.has_value());
        require(exact.error().code() == scanned.error().code());
        require(exact.error().position() == scanned.error().position());
        require(scanned.error().position() <= input.size());
        require(scanned.error().code() != jsoncons::cbor::cbor_errc::success);
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, std::size_t size)
{
    static const uint8_t empty_input = 0;
    const uint8_t* base = size == 0 ? &empty_input : data;
    byte_span input(base, size);
    const std::size_t p0 = size == 0 ? 0 : base[0] % (size + 1);
    const std::size_t mid = size / 2;

    const int fuzz_depth = size <= 2 ? read_options::default_max_nesting_depth : static_cast<int>(base[2] & 0x0f);
    const int depths[] = {0, 1, fuzz_depth, read_options::default_max_nesting_depth};

    for (int depth : depths)
    {
        exercise_input(input, depth);
        exercise_input(byte_span(base, mid), depth);
        exercise_input(byte_span(base + mid, size - mid), depth);
        exercise_input(byte_span(base + p0, size - p0), depth);
    }

    return 0;
}
