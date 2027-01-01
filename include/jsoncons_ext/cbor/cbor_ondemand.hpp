// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
// Original contribution by ky438 via PR #754

// See https://github.com/danielaparker/jsoncons for latest versionskip_string_chunks

#ifndef JSONCONS_EXT_CBOR_CBOR_ONDEMAND_HPP
#define JSONCONS_EXT_CBOR_CBOR_ONDEMAND_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <string>
#include <memory>

#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/utility/unicode_traits.hpp>
#include <jsoncons_ext/cbor/cbor_common.hpp>
#include <jsoncons_ext/cbor/cbor_error.hpp>
#include <jsoncons/utility/binary.hpp>
#include <jsoncons/utility/small_stack.hpp>
#include <jsoncons/utility/more_type_traits.hpp>
#include <jsoncons/utility/container_utils.hpp>

// Zero-copy access to CBOR data in its encoded form. Reading checks
// structural well-formedness once; the resulting items cannot fail.
// Tags are exposed, not interpreted: semantics such as bignums, string
// references and typed arrays belong to the parser and cursor.

namespace jsoncons {
namespace cbor {
namespace ondemand {

class read_options
{
public:
    static constexpr std::size_t default_max_nesting_depth = 1024;
private:
    std::size_t max_nesting_depth_ = default_max_nesting_depth;
    bool validate_utf8_ = true;
public:
    std::size_t max_nesting_depth() const noexcept
    {
        return max_nesting_depth_;
    }
    read_options& max_nesting_depth(std::size_t value) noexcept
    {
        max_nesting_depth_ = value;
        return *this;
    }
    bool validate_utf8() const noexcept
    {
        return validate_utf8_;
    }
    read_options& validate_utf8(bool value) noexcept
    {
        validate_utf8_ = value;
        return *this;
    }
};

constexpr std::size_t read_options::default_max_nesting_depth;

struct utf8_validation
{
    bool operator()(const uint8_t* p, uint64_t length) const noexcept
    {
        return unicode_traits::validate(p, length).ec == unicode_traits::unicode_errc{};
    }
};

struct no_utf8_validation
{
    constexpr bool operator()(const uint8_t* /*p*/, uint64_t /*length*/) const noexcept
    {
        return true;
    }
};

enum class access_errc
{
    success = 0,
    invalid_cbor_tag_content,
    result_out_of_range,
    type_mismatch,
    non_contiguous,
    key_not_found,
    invalid_utf8, 
};

class access_error_category_impl
    : public std::error_category
{
public:
    const char* name() const noexcept override
    {
        return "jsoncons::cbor::ondemand::access";
    }
    std::string message(int ec) const override
    {
        switch (static_cast<access_errc>(ec))
        {
            case access_errc::success:
                return "Success";
            case access_errc::invalid_cbor_tag_content:
                return "CBOR tag content does not conform to the tag's requirements";
            case access_errc::result_out_of_range:
                return "A numeric item is out of range";
            case access_errc::key_not_found:
                return "Key not found";
            case access_errc::type_mismatch:
                return "The CBOR value's type is incompatible with the requested type";
            case access_errc::non_contiguous:
                return "A zero-copy view cannot be returned";
            case access_errc::invalid_utf8:
                return "The text string contains invalid UTF-8";
            default:
                return "Unknown access error";
        }
    }
};

inline 
const std::error_category& access_error_category() noexcept
{
  static const access_error_category_impl instance;
  return instance;
}

inline 
std::error_code make_error_code(access_errc e) noexcept
{
    return std::error_code(static_cast<int>(e), access_error_category());
}

class access_error
{
    access_errc code_{};
    const uint8_t* ptr_{};
    
public:
    access_error() = default;

    access_error(access_errc ec, const uint8_t* ptr) noexcept
        : code_{ec}, ptr_{ptr}
    {
    }
    
    access_errc code() const noexcept
    {
        return code_;
    }

    const uint8_t* ptr() const noexcept
    {
        return ptr_;
    }

    std::string message() const
    {
        return make_error_code(code_).message();
    }
};

template <typename T>
using access_result = expected<T,access_error>;

// The major type of an item's head, after any leading tags. `simple` is
// major type 7: simple values and floats, told apart by the argument.
enum class cbor_type : uint8_t
{
    unsigned_integer = 0,
    negative_integer = 0x20,
    byte_string      = 0x40,
    text_string      = 0x60,
    array            = 0x80,
    map              = 0xa0,
    simple           = 0xe0,

    // Major type 7 specializations
    boolean          = 0xf5,
    null             = 0xf6,
    undefined        = 0xf7,
    float16          = 0xf9,
    float32          = 0xfa,
    float64          = 0xfb,

    // Semantic tag types: 0x100 + tag
    bignum           = 0xfc,
    bigdecimal       = 0xfd,
    bigfloat         = 0xfe,
    typed_array      = 0xa4,
    multi_dim_array  = 0x8C, 
};         

constexpr bool is_container(cbor::ondemand::cbor_type type) noexcept
{
    return (static_cast<uint8_t>(type) & 0xdf) ==
           static_cast<uint8_t>(cbor_type::array);
}

constexpr bool is_integer(cbor::ondemand::cbor_type type) noexcept
{
    return (static_cast<uint8_t>(type) & 0xdf) == 0;
}

constexpr bool is_floating_point(cbor::ondemand::cbor_type type) noexcept
{
    return type >= cbor_type::float16 &&
           type <= cbor_type::float64;
}
          
constexpr bool is_typed_array(cbor_type type) noexcept
{
    return type == cbor_type::typed_array;
}
          
constexpr bool is_multi_dim_array(cbor_type type) noexcept
{
    return type == cbor_type::multi_dim_array;
}

struct read_error
{
    cbor_errc code_{};
    std::size_t position_{0};
    
public:
    read_error() noexcept = default;

    read_error(cbor_errc ec) noexcept
        : code_{ec}
    {
    }
    
    read_error(cbor_errc ec, std::size_t position) noexcept
        : code_{ec}, position_{position}
    {
    }

    read_error(const read_error& other) noexcept = default;

    read_error(read_error&& other) noexcept = default;

    read_error& operator=(const read_error& other) noexcept = default;

    read_error& operator=(read_error&& other) noexcept = default;
    
    cbor_errc code() const noexcept
    {
        return code_;
    }
    std::size_t position() const noexcept
    {
        return position_;
    }

    std::string message() const
    {
        std::string str(make_error_code(code_).message());
        str.append(" at position ");
        append_to_string(position_, str);
        return str;
    }
};

inline bool check_msb_clear(
    jsoncons::span<const uint8_t> bytes,
    std::size_t element_size,
    std::size_t& next_msb) noexcept
{
    while (next_msb < bytes.size())
    {
        if ((bytes[next_msb] & 0x80) != 0)
        {
            return false;
        }

        // Avoid overflow when advancing to the next element.
        if (bytes.size() - next_msb <= element_size)
        {
            next_msb = element_size - (bytes.size() - next_msb);
            return true;
        }

        next_msb += element_size;
    }

    next_msb -= bytes.size();
    return true;
}

inline
cbor_errc read_unsigned_integer(uint8_t info, const uint8_t*& pos, const uint8_t* end, uint64_t& value)
{
    if (info < 24)
    {
        value = info;
        return cbor_errc{};
    }

    const uint8_t* p = pos;
    switch (info)
    {
        case 0x18: // Unsigned integer (one-byte uint8_t follows)
        {
            if (static_cast<std::size_t>(end - p) < 1)
            {
                return  cbor_errc::length_too_large;
            }
            value = *p;
            pos = ++p;
            return cbor_errc{};
        }
        case 0x19: // Unsigned integer (two-byte uint16_t follows)
        {
            const std::size_t length = 2;
            if (static_cast<std::size_t>(end - p) < length)
            {
                return  cbor_errc::length_too_large;
            }
            value = binary::big_to_native<uint16_t>(p, sizeof(uint16_t));
            p += length;
            pos = p;
            return cbor_errc{};
        }
        case 0x1a: // Unsigned integer (four-byte uint32_t follows)
        {
            const std::size_t length = 4;
            if (static_cast<std::size_t>(end - p) < length)
            {
                return  cbor_errc::length_too_large;
            }
            value = binary::big_to_native<uint32_t>(p, sizeof(uint32_t));
            p += length;
            pos = p;
            return cbor_errc{};
        }
        case 0x1b: // Unsigned integer (eight-byte uint64_t follows)
        {
            const std::size_t length = 8;
            if (static_cast<std::size_t>(end - p) < length)
            {
                return  cbor_errc::length_too_large;
            }
            value = binary::big_to_native<uint64_t>(p, sizeof(uint64_t));
            p += length;
            pos = p;
            return cbor_errc{};
        }
        default:
            return info == jsoncons::cbor::detail::additional_info::indefinite_length ? cbor_errc::unknown_type : cbor_errc::reserved_additional_info;
    }
}

// Iterates an item's leading tag numbers.
class tag_iterator
{
    const uint8_t* pos_{nullptr};    // nullptr when exhausted
    const uint8_t* stop_{nullptr};   // first byte of the untagged head
    uint64_t value_{0};
public:
    using value_type = uint64_t;
    using reference = uint64_t;
    using pointer = void;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::input_iterator_tag;

    tag_iterator() noexcept = default;

    uint64_t operator*() const noexcept
    {
        assert(pos_ != nullptr);
        return value_;
    }

    tag_iterator& operator++() noexcept
    {
        advance();
        return *this;
    }

    tag_iterator operator++(int) noexcept
    {
        tag_iterator temp = *this;
        advance();
        return temp;
    }

    friend bool operator==(const tag_iterator& a, const tag_iterator& b) noexcept
    {
        return a.pos_ == b.pos_;
    }

    friend bool operator!=(const tag_iterator& a, const tag_iterator& b) noexcept
    {
        return a.pos_ != b.pos_;
    }

private:
    friend class tag_view;

    tag_iterator(const uint8_t* pos, const uint8_t* stop) noexcept
        : pos_(pos), stop_(stop), value_(0)
    {
        advance();
    }

    void advance() noexcept
    {
        if (pos_ == nullptr || pos_ >= stop_ || decode_major_type(*pos_) != cbor_major_type::tag)
        {
            pos_ = nullptr;
            return;
        }

        const uint8_t info = decode_additional_info(*pos_++);
        cbor_errc ec = read_unsigned_integer(info, pos_, stop_, value_);
        if (ec != cbor_errc{})
        {
            pos_ = nullptr;
        }
    }
};

class tag_view
{
    const uint8_t* first_{nullptr};
    const uint8_t* stop_{nullptr};
public:
    using iterator = tag_iterator;
    using const_iterator = tag_iterator;

    iterator begin() const noexcept { return tag_iterator(first_, stop_); }
    iterator end() const noexcept { return tag_iterator(); }
    bool empty() const noexcept { return first_ == stop_; }
    uint64_t front() const noexcept {return empty() ? no_tag : *begin();}

//private:
    friend class cbor_item;
    tag_view(const uint8_t* first, const uint8_t* stop) noexcept : first_(first), stop_(stop) {}
};

class reverse_tag_iterator
{
    const uint8_t* begin_ = nullptr;
    const uint8_t* current_ = nullptr;
    std::uint64_t value_{0};

    static const uint8_t* previous(const uint8_t* begin, const uint8_t* end) noexcept
    {
        const uint8_t* last = nullptr;

        for (auto p = begin; p < end && decode_major_type(*p) == cbor_major_type::tag; )
        {
            last = p;
            std::size_t size = head_size(decode_additional_info(*p));
            if ((std::size_t(end - p)) < size)
            {
                break;
            }
            p += size;
        }

        return last;
    }

    static uint64_t tag_value(const uint8_t* p, const uint8_t* end) noexcept
    {
        if (p == nullptr || p == end)
        {
            return 0;
        }

        uint8_t info = decode_additional_info(*p);
        ++p;
        uint64_t value{0};
        read_unsigned_integer(info, p, end, value);
        return value;
    }

public:
    using iterator_category = std::input_iterator_tag;
    using value_type = uint64_t;
    using difference_type = std::ptrdiff_t;
    using pointer = void;
    using reference = uint64_t;

    reverse_tag_iterator() noexcept = default;

    reverse_tag_iterator(
        const uint8_t* begin,
        const uint8_t* end) noexcept
        : begin_(begin), current_(previous(begin, end)), value_(tag_value(current_,end))
    {
    }

    reference operator*() const noexcept
    {
        return value_;
    }

    reverse_tag_iterator& operator++() noexcept
    {
        const uint8_t* end = current_; 
        current_ = previous(begin_, current_);
        value_ = tag_value(current_,end);
        return *this;
    }

    reverse_tag_iterator operator++(int) noexcept
    {
        auto tmp = *this;
        ++*this;
        return tmp;
    }

    friend bool operator==(const reverse_tag_iterator& a, const reverse_tag_iterator& b) noexcept
    {
        return a.current_ == b.current_;
    }

    friend bool operator!=(const reverse_tag_iterator& a, const reverse_tag_iterator& b) noexcept
    {
        return a.current_ != b.current_;
    }
};

class reverse_tag_view
{
    const uint8_t* first_{nullptr};
    const uint8_t* stop_{nullptr};
public:
    using iterator = reverse_tag_iterator;
    using const_iterator = reverse_tag_iterator;

    iterator begin() const noexcept { return reverse_tag_iterator(first_, stop_); }
    iterator end() const noexcept { return reverse_tag_iterator(); }
    bool empty() const noexcept { return first_ == stop_; }
    uint64_t front() const noexcept {return empty() ? no_tag : *begin();}

//private:
    friend class cbor_item;
    reverse_tag_view(const uint8_t* first, const uint8_t* stop) noexcept : first_(first), stop_(stop) {}
};

struct identity_transform
{
    template <typename T>
    constexpr T operator()(T value) const noexcept
    {
        return value;
    }
};

namespace detail {

    JSONCONS_INLINE_CONSTEXPR cbor_type simple_types[32] =
    {
        cbor_type::simple,    // 0
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,    // 4
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,    // 8
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,    // 12
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,    // 16
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::boolean,   // 20
        cbor_type::boolean,
        cbor_type::null,
        cbor_type::undefined,
        cbor_type::simple,    // 24
        cbor_type::float16,
        cbor_type::float32,
        cbor_type::float64,
        cbor_type::simple,    // 28
        cbor_type::simple,
        cbor_type::simple,
        cbor_type::simple
    };

    JSONCONS_INLINE_CONSTEXPR cbor_type U = cbor_type::unsigned_integer;
    JSONCONS_INLINE_CONSTEXPR cbor_type B = cbor_type::bignum;
    JSONCONS_INLINE_CONSTEXPR cbor_type D = cbor_type::bigdecimal;
    JSONCONS_INLINE_CONSTEXPR cbor_type F = cbor_type::bigfloat;
    JSONCONS_INLINE_CONSTEXPR cbor_type M = cbor_type::multi_dim_array;
    JSONCONS_INLINE_CONSTEXPR cbor_type T = cbor_type::typed_array;

    JSONCONS_INLINE_CONSTEXPR cbor_type tagged_types[0x58] =
    {
        U, U, B, B, D, F, U, U, // 0x00-0x07
        U, U, U, U, U, U, U, U, // 0x08-0x0f
        U, U, U, U, U, U, U, U, // 0x10-0x17
        U, U, U, U, U, U, U, U, // 0x18-0x1f
        U, U, U, U, U, U, U, U, // 0x20-0x27
        M, U, U, U, U, U, U, U, // 0x28-0x2f
        U, U, U, U, U, U, U, U, // 0x30-0x37
        U, U, U, U, U, U, U, U, // 0x38-0x3f
        T, T, T, T, T, T, T, T, // 0x40-0x47
        T, T, T, T, U, T, T, T, // 0x48-0x4f
        T, T, T, T, T, T, T, T  // 0x50-0x57
    };

    inline cbor_type classify_tag(uint64_t tag, cbor_type type)
    {
        if (tag < 0x58)
        {
            const auto t = tagged_types[tag];
            return t != U ? t : type;
        }

        return tag == 0x0410 ? M : type;
    }

    struct item_head
    {
        cbor::cbor_major_type major_type;
        uint8_t additional_info;
        uint64_t value;

        item_head() noexcept = default;

        item_head(cbor::cbor_major_type major_type, 
            uint8_t additional_info, 
            uint64_t value)
            : major_type{major_type}, additional_info(additional_info), value(value) 
        {
        }

        bool indefinite() const noexcept
        {
            return additional_info == cbor::detail::additional_info::indefinite_length;
        }

        bool is_container() const noexcept
        {
            return cbor::is_container(major_type);
        }

        bool is_integer() const noexcept
        {
            return cbor::is_integer(major_type);
        }
    };

    static_assert(std::is_trivial<item_head>::value,
        "item_head must be trivial");
    static_assert(std::is_trivially_copyable<item_head>::value,
        "item_head must be trivially copyable");
    static_assert(std::is_trivially_copy_constructible<item_head>::value,
        "item_head must be trivially copy constructible");
    static_assert(std::is_trivially_copy_assignable<item_head>::value,
        "item_head must be trivially copy assignable");
    static_assert(std::is_trivially_destructible<item_head>::value,
        "item_head must be trivially destructible");

// Read functions

    inline
    expected<item_head,cbor_errc> read_head(const uint8_t*& p, const uint8_t* end)
    {
        using result_type = expected<item_head,cbor_errc>;

        if (p == end)
        {
            return result_type(unexpect, cbor_errc::unexpected_eof);
        }

        const uint8_t initial = *p++;
        cbor::cbor_major_type major_type = cbor::decode_major_type(initial);
        uint8_t additional_info = cbor::decode_additional_info(initial);
        uint64_t value = 0;

        if (additional_info == cbor::detail::additional_info::indefinite_length)
        {
            if (!allows_indefinite_length(major_type))
            {
                return result_type(unexpect, cbor_errc::unknown_type);
            }
        }
        else 
        {
            cbor_errc ec = read_unsigned_integer(additional_info, p, end, value);
            if (ec != cbor_errc{})
            {
                return result_type(unexpect, ec);
            }

            // RFC 8949 3.3: a two-byte encoding of a simple value below 32
            // is not well-formed.
            if (major_type == cbor::cbor_major_type::simple &&
                additional_info == 24 && value < 32)
            {
                return result_type(unexpect, cbor_errc::unknown_type);
            }
        }

        return result_type(in_place, major_type, additional_info, value);
    }

    // Head of the item's content, past any leading semantic tags.
    JSONCONS_FORCE_INLINE 
    expected<item_head,cbor_errc> read_value_head(const uint8_t*& p, const uint8_t* end)
    {
        using result_type = expected<item_head,cbor_errc>;
        if (p >= end)
        {
            return result_type(unexpect, cbor_errc::unexpected_eof);
        }

        uint64_t tag{cbor::no_tag};
        while (p < end && decode_major_type(*p) == cbor_major_type::tag)
        {
            uint8_t info = decode_additional_info(*p++);
            cbor_errc ec = read_unsigned_integer(info, p, end, tag);
            if (ec != cbor_errc{})
            {
                return result_type(unexpect, ec);
            }
        }

        return read_head(p, end);
    }

    template <typename Validation>
    cbor_errc skip_string_chunks(const uint8_t*& p, const uint8_t* end,
        cbor::cbor_major_type expected_major, Validation validation)
    {
        for (;;)
        {
            if (p >= end)
            {
                return cbor_errc::unexpected_eof;
            }
            if (*p == 0xff)
            {
                ++p;
                return cbor_errc{};
            }

            auto head_result = read_head(p, end);
            if (!head_result)
            {
                return head_result.error();
            }
            item_head chunk = *head_result;
            if (chunk.major_type != expected_major || chunk.indefinite())
            {
                return cbor_errc::illegal_chunked_string;
            }
            if (static_cast<uint64_t>(end - p) < chunk.value)
            {
                return cbor_errc::length_too_large;
            }
            if (!validation(p, chunk.value))
            {
                return cbor_errc::invalid_utf8;
            }
            p += static_cast<std::size_t>(chunk.value);
        }
    }

    // Skips the payload of any non-container head in place.
    template <typename Validation>
    cbor_errc skip_scalar_or_string(const item_head& head, const uint8_t*& p, const uint8_t* end, Validation validation)
    {
        if (head.major_type == cbor::cbor_major_type::byte_string)
        {
            if (head.indefinite())
            {
                return skip_string_chunks(p, end, head.major_type, no_utf8_validation{});
            }
            if (static_cast<uint64_t>(end - p) < head.value)
            {
                return cbor_errc::length_too_large;
            }
            p += static_cast<std::size_t>(head.value);
            return cbor_errc{};
        }
        if (head.major_type == cbor::cbor_major_type::text_string)
        {
            if (head.indefinite())
            {
                return skip_string_chunks(p, end, head.major_type, validation);
            }
            if (static_cast<uint64_t>(end - p) < head.value)
            {
                return cbor_errc::length_too_large;
            }
            if (!validation(p, head.value))
            {
                return cbor_errc::invalid_utf8;
            }
            p += static_cast<std::size_t>(head.value);
            return cbor_errc{};
        }
        if (cbor::is_integer(head.major_type) || head.major_type == cbor::cbor_major_type::simple)
        {
            return cbor_errc{};
        }
        return cbor_errc::unknown_type;
    }

    // Items left in an open container, or a marker for an indefinite-length
    // one, which ends at a break: arrays allow it before any element, maps
    // only between entries.
    constexpr uint64_t indefinite_array_marker = UINT64_MAX;
    constexpr uint64_t indefinite_map_key_marker = UINT64_MAX - 1;
    constexpr uint64_t indefinite_map_value_marker = UINT64_MAX - 2;

    // Cap definite-length counts just beyond what the remaining input can
    // accommodate, since each item requires at least one byte and each map
    // entry requires at least two. This prevents count overflow and collisions
    // with indefinite-length markers while preserving error reporting at the
    // first malformed item or unexpected EOF.
    inline uint64_t remaining_items(
        const item_head& head,
        std::size_t available) noexcept
    {
        const bool is_map =
            head.major_type == cbor::cbor_major_type::map;

        if (head.indefinite())
        {
            return is_map
                ? indefinite_map_key_marker
                : indefinite_array_marker;
        }

        const uint64_t limit = static_cast<uint64_t>(available);

        if (is_map)
        {
            return 2 * (std::min)(head.value, limit / 2 + 1);
        }

        return (std::min)(head.value, limit + 1);
    }

    // Skips the remainder of an item whose head has just been read.
    // Traverses containers iteratively, with nesting bounded by
    // max_nesting_depth rather than the call stack. The innermost
    // container's state is held in `current`; enclosing states are
    // saved on `open`, above a root state of zero.

    template <typename Validation>
    cbor_errc skip_value(const uint8_t*& p,
                             const uint8_t* end,
                             item_head head,
                             std::size_t max_nesting_depth,
                             Validation validation)
    {
        small_stack<uint64_t, 32> open;
        uint64_t current = 0;

        for (;;)
        {
            if (head.is_container())
            {
                if (JSONCONS_UNLIKELY(
                        open.size() >= max_nesting_depth))
                {
                    return cbor_errc::max_nesting_depth_exceeded;
                }

                const uint64_t remaining =
                    remaining_items(
                        head, static_cast<std::size_t>(end - p));

                if (remaining != 0)
                {
                    open.push(current);
                    current = remaining;
                }
            }
            else
            {
                auto ec = skip_scalar_or_string(
                    head, p, end, validation);

                if (ec != cbor_errc{})
                {
                    return ec;
                }
            }

            // Find the next item, unwinding completed containers.
            for (;;)
            {
                if (current == 0)
                {
                    if (open.empty())
                    {
                        return cbor_errc{};
                    }

                    current = open.pop();
                    continue;
                }

                if (current < indefinite_map_value_marker)
                {
                    --current;
                    break;
                }

                if (current == indefinite_map_value_marker)
                {
                    current = indefinite_map_key_marker;
                    break;
                }

                // Indefinite array element or map key.
                if (p == end)
                {
                    return cbor_errc::unexpected_eof;
                }

                if (*p == 0xff)
                {
                    ++p;
                    current = open.pop();
                    continue;
                }

                if (current == indefinite_map_key_marker)
                {
                    current = indefinite_map_value_marker;
                }

                break;
            }

            auto head_result = read_value_head(p, end);
            if (!head_result)
            {
                return head_result.error();
            }

            head = *head_result;
        }
    }

// Returns the end of a previously validated item whose head has just
// been read. Definite-length containers are traversed without a stack
// by accumulating their item counts. Indefinite-length containers are
// skipped in place using skip_value, without restarting the traversal.

inline const uint8_t* skip_checked(
    const uint8_t* p,
    const uint8_t* end,
    item_head head)
{
    uint64_t left = 0;

    for (;;)
    {
        if (head.is_container())
        {
            if (head.indefinite())
            {
                auto ec = skip_value(
                    p, end, head,
                    (std::numeric_limits<std::size_t>::max)(),
                    no_utf8_validation{});

                assert(ec == cbor_errc{});
                (void)ec;
            }
            else
            {
                left +=
                    head.major_type == cbor::cbor_major_type::map
                    ? 2 * head.value
                    : head.value;
            }
        }
        else
        {
            auto ec = skip_scalar_or_string(
                head, p, end, no_utf8_validation{});

            assert(ec == cbor_errc{});
            (void)ec;
        }

        if (left == 0)
        {
            return p;
        }

        --left;

        auto head_result = read_value_head(p, end);
        assert(head_result);
        head = *head_result;
    }
}

    struct item_access;

} // namespace detail

// A zero-copy view of one complete, structurally well-formed CBOR item:
// its leading tags, head and content. Obtained only from read_sequence, read_item
// or children(). Borrows the scanned bytes and must not outlive them.
class cbor_item
{
    const uint8_t* data_;
    std::size_t size_;
    cbor::cbor_major_type major_type_;
    uint8_t additional_info_;
    cbor_type type_;
    uint64_t value_;
    const uint8_t* content_{nullptr};   // first byte after the untagged head
public:
    friend expected<void, access_error > validate_utf8(const cbor_item& item) noexcept;

    // Helper types
    struct full_integer;
    struct bignum;
    struct decimal_fraction_full_exp;
    struct decimal_fraction;
    struct bigfloat_full_exp;
    struct bigfloat;
    struct multi_array;

    // The item's complete encoding, including leading tags.
    span<const uint8_t> encoded_bytes() const noexcept
    {
        return span<const uint8_t>(data_, size_);
    }

    cbor_major_type major_type() const noexcept
    {
        return major_type_;
    }

    uint8_t additional_info() const noexcept
    {
        return additional_info_;
    }

    cbor_type type() const noexcept
    {
        return type_;
    }

    bool is_container() const noexcept
    {
        return cbor::is_container(major_type_);
    }

    bool is_integer() const noexcept
    {
        return cbor::is_integer(major_type_);
    }

    bool is_floating_point() const noexcept
    {
        return ondemand::is_floating_point(type_);
    }

    bool is_array() const noexcept
    {
        return type() == cbor_type::array;
    }

    bool is_map() const noexcept
    {
        return type() == cbor_type::map;
    }

    bool is_typed_array() const noexcept
    {
        return ondemand::is_typed_array(type_);
    }

    bool is_multi_dim_array() const noexcept
    {
        return ondemand::is_multi_dim_array(type_);
    }

    typed_array_type element_type() const noexcept
    {
        const auto tags = reverse_tags();
        if (tags.empty())
        {
            return typed_array_type{};
        }
        const uint64_t tag = tags.front();

        return typed_array_element_type(tag);
    }

    // The head's argument (RFC 8949 3): an integer's value, a string's
    // length, a container's count, or a simple value's number (a float's
    // bit pattern). Zero when indefinite.
    uint64_t argument() const noexcept
    {
        return value_;
    }

    bool indefinite() const noexcept
    {
        return additional_info_ == cbor::detail::additional_info::indefinite_length;
    }

    class child_iterator;
    class child_view;
    class typed_array_view;
    class map_iterator;
    class map_view;

    // The item's leading tag numbers, outermost first.
    tag_view tags() const noexcept;
    reverse_tag_view reverse_tags() const noexcept;

    // The data items this item is made of: an array's elements, a map's
    // keys and values alternating, or the definite-length chunks of an
    // indefinite-length string (RFC 8949 3.2.3). Empty for anything else.
    child_view children() const noexcept;

    typed_array_view as_typed_array() const noexcept;

    // The data items this item is made of: an array's elements, a map's
    // keys and values alternating, or the definite-length chunks of an
    // indefinite-length string (RFC 8949 3.2.3). Empty for anything else.
    map_view as_map() const noexcept;

    // The typed accessors return false, leaving `value` unchanged, if the
    // item is not of that kind or range.
    access_result<uint64_t> get_uint64() const noexcept;

    access_result<int64_t> get_int64() const noexcept;

    access_result<cbor_item::full_integer> get_full_integer() const noexcept;

    access_result<bool> get_bool() const noexcept;

    access_result<float> get_float() const noexcept;

    access_result<double> get_double() const noexcept;

    // Zero-copy string content. False for indefinite-length strings,
    // whose chunks are their children.
    access_result<jsoncons::string_view> get_string() const noexcept;

#if defined(JSONCONS_HAS_CHAR8)
    access_result<jsoncons::u8string_view> get_u8string() const noexcept
    {
        auto str = get_string();
        if (!str)
        {
            return access_result<jsoncons::u8string_view>(jsoncons::unexpect, str.error());
        }
        return access_result<jsoncons::u8string_view>(jsoncons::u8string_view(reinterpret_cast<const char8_t*>((*str).data()), (*str).size()));
    }
#endif

    access_result<span<const uint8_t>> get_byte_string() const noexcept;

    // Copies string content, assembling chunked strings. `value` is replaced
    // on success, unchanged on failure, and may alias the item's bytes.

    template <typename StringLike,typename std::enable_if<ext_traits::is_string_like<StringLike>::value && ext_traits::is_narrow_char<typename StringLike::value_type>::value, int>::type = 0>
    access_result<void> copy_string(StringLike& dest) const;

    template <typename ByteStringLike,typename std::enable_if<!ext_traits::is_string_like<ByteStringLike>::value && ext_traits::is_byte_string_like<ByteStringLike>::value, int>::type = 0>
    access_result<void> copy_byte_string(ByteStringLike& dest) const;

    // copy_typed_array

    template <typename ResizableArray,typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value &&
        ext_traits::is_fixed_width_unsigned_integer_up_to_64<typename ResizableArray::value_type>::value, int>::type = 0>
    access_result<void> copy_typed_array(ResizableArray& dest) const;

    template <typename ResizableArray,typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value &&
        ext_traits::is_fixed_width_signed_integer_up_to_64<typename ResizableArray::value_type>::value, int>::type = 0>
    access_result<void> copy_typed_array(ResizableArray& dest) const;

    template <typename ResizableArray,typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value &&
        std::is_floating_point<typename ResizableArray::value_type>::value && 
        sizeof(typename ResizableArray::value_type) <= sizeof(uint64_t), int>::type = 0>
    access_result<void> copy_typed_array(ResizableArray& dest) const;

    template <typename ResizableArray,typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value &&
        std::is_trivially_copyable<typename ResizableArray::value_type>::value && 
        sizeof(typename ResizableArray::value_type) == sizeof(uint64_t)*2, int>::type = 0>
    access_result<void> copy_typed_array(ResizableArray& dest) const;

    // copy_array

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        std::is_floating_point<typename BackInsertable::value_type>::value && 
        sizeof(typename BackInsertable::value_type) == sizeof(double), int>::type = 0>
    access_result<void> copy_array(BackInsertable& dest) const;

    template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        std::is_floating_point<typename BackInsertable::value_type>::value && 
        sizeof(typename BackInsertable::value_type) == sizeof(float), int>::type = 0>
    access_result<void> copy_array(BackInsertable& dest) const;

    // Integer

    template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_unsigned_integer<typename BackInsertable::value_type>::value &&
        sizeof(typename BackInsertable::value_type) >= sizeof(uint64_t), int>::type = 0>
    access_result<void> copy_array(BackInsertable& dest) const;

    template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_unsigned_integer<typename BackInsertable::value_type>::value &&
        sizeof(typename BackInsertable::value_type) < sizeof(uint64_t), int>::type = 0>
    access_result<void> copy_array(BackInsertable& dest) const;

    template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_signed_integer<typename BackInsertable::value_type>::value &&
        sizeof(typename BackInsertable::value_type) <= sizeof(int64_t), int>::type = 0>
    access_result<void> copy_array(BackInsertable& dest) const;

    template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_signed_integer<typename BackInsertable::value_type>::value &&
        sizeof(int64_t) < sizeof(typename BackInsertable::value_type), int>::type = 0>
    access_result<void> copy_array(BackInsertable& dest) const;

    template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        std::is_same<typename BackInsertable::value_type,bool>::value, int>::type = 0>
    access_result<void> copy_array(BackInsertable& dest) const;

    template <typename BackEmplaceable,typename std::enable_if<ext_traits::is_back_emplaceable<BackEmplaceable>::value &&
        ext_traits::has_nothrow_clear<BackEmplaceable>::value &&
        ext_traits::has_mutable_back<BackEmplaceable>::value &&
        ext_traits::is_string_like<typename BackEmplaceable::value_type>::value &&
        ext_traits::is_narrow_char<typename BackEmplaceable::value_type::value_type>::value, int>::type = 0>
    access_result<void> copy_array(BackEmplaceable& dest) const;

    template <typename BackEmplaceable,typename std::enable_if<ext_traits::is_back_emplaceable<BackEmplaceable>::value &&
        ext_traits::has_nothrow_clear<BackEmplaceable>::value &&
        ext_traits::has_mutable_back<BackEmplaceable>::value &&
        ext_traits::is_byte_string_like<typename BackEmplaceable::value_type>::value, int>::type = 0>
    access_result<void> copy_array(BackEmplaceable& dest) const;

    access_result<decimal_fraction> get_decimal_fraction() const noexcept;

    access_result<decimal_fraction_full_exp> get_decimal_fraction_full_exp() const noexcept;

    access_result<bigfloat> get_bigfloat() const noexcept;

    access_result<bigfloat_full_exp> get_bigfloat_full_exp() const noexcept;

    access_result<bignum> get_bignum() const noexcept;

    access_result<multi_array> get_multi_array() const noexcept;

private:
    friend struct detail::item_access;

    cbor_item() noexcept = default;

    cbor_item(const std::uint8_t* data, std::size_t size, 
        cbor::cbor_major_type major_type, 
        uint8_t additional_info,
        cbor_type type,
        uint64_t value,
        const uint8_t* content) noexcept
        : data_(data), size_(size), 
          major_type_(major_type), additional_info_(additional_info), type_(type), value_(value), 
          content_(content)
    {
    }

    // A string's content: its payload, or its chunks' payloads in order.
    std::size_t content_size() const noexcept;
    void copy_content(uint8_t* out) const noexcept;

    template <typename T, typename ResizableArray, typename Transform, typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value, int>::type = 0>
    access_result<void> copy_typed_array_widen(uint64_t tag, ResizableArray& dest, Transform transform) const;
    template <typename ResizableArray, typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value, int>::type = 0>
    access_result<void> copy_typed_array_same_width(uint64_t tag, ResizableArray& dest) const;

    access_result<void> check_typed_array_msb_clear(uint64_t tag) const;
};

static_assert(std::is_trivially_copyable<cbor_item>::value,
    "cbor_item must be trivially copyable");
static_assert(std::is_trivially_copy_constructible<cbor_item>::value,
    "cbor_item must be trivially copy constructible");
static_assert(std::is_trivially_copy_assignable<cbor_item>::value,
    "cbor_item must be trivially copy assignable");
static_assert(std::is_trivially_destructible<cbor_item>::value,
    "cbor_item must be trivially destructible");

struct cbor_item::full_integer
{
    bool is_negative{false};
    std::uint64_t argument{0};
};

struct cbor_item::bignum
{
    bool is_negative{false};
    jsoncons::span<const uint8_t> argument;
};

struct cbor_item::decimal_fraction_full_exp
{
    full_integer exponent{};
    cbor_item mantissa;
};

struct cbor_item::decimal_fraction
{
    std::int64_t exponent{};
    cbor_item mantissa;
};

struct cbor_item::bigfloat_full_exp
{
    full_integer exponent{};
    cbor_item mantissa;
};

struct cbor_item::bigfloat
{
    std::int64_t exponent{};
    cbor_item mantissa;
};

struct cbor_item::multi_array
{
    array_layout layout;
    cbor_item shape;
    cbor_item elements;
};

namespace detail {

    struct item_access
    {
        static cbor_item make(const uint8_t* data, std::size_t size, 
            cbor::cbor_major_type major_type, uint8_t additional_info, uint64_t value,
            const uint8_t* content) noexcept
        {
            cbor_type type;
            // set cbor_type
            if (major_type == cbor_major_type::simple)
            {
                type = simple_types[additional_info];
            }
            else
            {
                type = static_cast<cbor_type>(static_cast<uint8_t>(major_type) << 5);

                uint64_t tag = cbor::no_tag;
                tag_view tags(data, content-head_size(additional_info));
                for (auto t : tags)
                {
                    tag = t;
                }
                if (tag != cbor::no_tag)
                {
                    type = classify_tag(tag, type);
                }
            }

            return cbor_item(data, size, 
                major_type, additional_info, type, value, content);
        }
    };

} // namespace detail

// read functions

struct cbor_sequence
{
    cbor_item head;
    span<const uint8_t> tail;
};

// Scans the first item in `input`, checking its structure, and returns it
// with the bytes that follow. Errors report where reading stopped.
// Allocates only when nesting exceeds 32 open containers.

inline expected<cbor_sequence, read_error>
read_sequence(span<const uint8_t> input,
              read_options options = read_options{})
{
    using result_type =
        expected<cbor_sequence, read_error>;

    if (input.empty())
    {
        return result_type(
            unexpect, cbor_errc::unexpected_eof, 0);
    }

    const uint8_t* p = input.data();
    const uint8_t* end = p + input.size();

    auto head_result = detail::read_value_head(p, end);

    if (!head_result)
    {
        return result_type(
            unexpect,
            head_result.error(),
            static_cast<std::size_t>(p - input.data()));
    }

    const detail::item_head& head = *head_result;
    const uint8_t* const content = p;

    const cbor_errc ec = options.validate_utf8()
        ? detail::skip_value(
            p, end, head,
            options.max_nesting_depth(),
            utf8_validation{})
        : detail::skip_value(
            p, end, head,
            options.max_nesting_depth(),
            no_utf8_validation{});

    if (ec != cbor_errc{})
    {
        return result_type(
            unexpect,
            ec,
            static_cast<std::size_t>(p - input.data()));
    }

    return cbor_sequence{
        detail::item_access::make(
            input.data(),
            static_cast<std::size_t>(p - input.data()),
            head.major_type,
            head.additional_info,
            head.value,
            content),
        span<const uint8_t>(p, static_cast<std::size_t>(end - p))
    };
}


// Like read_sequence, but `input` must hold exactly one item: trailing bytes are
// cbor_errc::trailing_data.
inline expected<cbor_item, read_error> read_item(span<const uint8_t> input,
    read_options options = read_options{})
{
    auto seq = read_sequence(input, options);
    if (!seq)
    {
        return expected<cbor_item, read_error>(unexpect, seq.error());
    }
    if (!seq.value().tail.empty())
    {
        return expected<cbor_item, read_error>(unexpect,
            cbor_errc::trailing_data, seq.value().head.encoded_bytes().size());
    }
    return seq.value().head;
}

// Reject temporary owning containers, whose items would dangle.
template <typename Container>
expected<cbor_sequence, read_error> read_sequence(const Container&&, read_options = read_options{}) = delete;
template <typename Container>
expected<cbor_item, read_error> read_item(const Container&&, read_options = read_options{}) = delete;

inline tag_view cbor_item::tags() const noexcept
{
    // Leading tags occupy [start of encoding, start of untagged head).
    return tag_view(data_, content_ - cbor::head_size(additional_info_));
}

inline reverse_tag_view cbor_item::reverse_tags() const noexcept
{
    // Leading tags occupy [start of encoding, start of untagged head).
    return reverse_tag_view(data_, content_ - cbor::head_size(additional_info_));
}

// Iterates an item's children, measuring each once. The last child of a
// definite-length container ends where its parent does, so is not measured.
class cbor_item::child_iterator
{
    const uint8_t* pos_{nullptr};    // current child's begin, nullptr when exhausted
    const uint8_t* next_{nullptr};   // current child's end, the next child's begin
    const uint8_t* end_{nullptr};    // the parent's end
    uint64_t remaining_{0};    // raw children left; indefinite ends at a break
    detail::item_head head_;
    const uint8_t* content_{nullptr};
public:
    using value_type = cbor_item;
    using reference = cbor_item;
    using pointer = void;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::input_iterator_tag;

    child_iterator() noexcept = default;
    child_iterator(const child_iterator& other) = default;
    child_iterator& operator=(const child_iterator& other) = default;

    cbor_item operator*() const noexcept
    {
        assert(pos_ != nullptr);
        return detail::item_access::make(
            pos_, static_cast<std::size_t>(next_ - pos_),
            head_.major_type, head_.additional_info, head_.value, content_);
    }

    child_iterator& operator++()
    {
        advance();
        return *this;
    }

    child_iterator operator++(int)
    {
        child_iterator temp = *this;
        advance();
        return temp;
    }

    friend bool operator==(const child_iterator& a, const child_iterator& b) noexcept
    {
        return a.pos_ == b.pos_;
    }

    friend bool operator!=(const child_iterator& a, const child_iterator& b) noexcept
    {
        return a.pos_ != b.pos_;
    }

private:
    friend class child_view;

    child_iterator(const uint8_t* first, const uint8_t* end, uint64_t remaining)
        : pos_(nullptr), next_(first), end_(end), remaining_(remaining), content_(nullptr)
    {
        advance();
    }

    void advance()
    {
        pos_ = next_;
        if (remaining_ == detail::indefinite_array_marker)
        {
            if (*pos_ == 0xff)
            {
                pos_ = nullptr;
                return;
            }
        }
        else if (remaining_ == 0)
        {
            pos_ = nullptr;
            return;
        }
        else
        {
            --remaining_;
        }

        const uint8_t* p = pos_;
        auto head_result = detail::read_value_head(p, end_);
        assert(head_result);
        head_ = *head_result;
        content_ = p;
        next_ = remaining_ == 0 ? end_ : detail::skip_checked(p, end_, head_);
    }
};

static_assert(std::is_trivially_copyable<cbor_item::child_iterator>::value,
    "cbor_item::child_iterator must be trivially copyable");
static_assert(std::is_trivially_copy_constructible<cbor_item::child_iterator>::value,
    "cbor_item::child_iterator must be trivially copy constructible");
static_assert(std::is_trivially_copy_assignable<cbor_item::child_iterator>::value,
    "cbor_item::child_iterator must be trivially copy assignable");
static_assert(std::is_trivially_destructible<cbor_item::child_iterator>::value,
    "cbor_item::child_iterator must be trivially destructible");

class cbor_item::child_view
{
    const uint8_t* first_{nullptr};
    const uint8_t* end_{nullptr};
    uint64_t remaining_{0};
public:
    using value_type = cbor_item;
    using reference = value_type;
    using iterator = child_iterator;
    using const_iterator = iterator;

    child_iterator begin() const
    {
        return first_ == nullptr ? child_iterator() : child_iterator(first_, end_, remaining_);
    }

    child_iterator end() const noexcept
    {
        return child_iterator();
    }

    bool empty() const noexcept
    {
        return first_ == nullptr ||
            (remaining_ == detail::indefinite_array_marker
                ? *first_ == 0xff : remaining_ == 0);
    }

private:
    friend class cbor_item;
    child_view(const uint8_t* first, const uint8_t* end, uint64_t remaining) noexcept
        : first_(first), end_(end), remaining_(remaining)
    {
    }
};

// Iterates an item's children, measuring each once. The last child of a
// definite-length container ends where its parent does, so is not measured.
class cbor_item::map_iterator
{
public:
    const uint8_t* pos_{nullptr};    // current child's begin, nullptr when exhausted
    const uint8_t* next_{nullptr};   // current child's end, the next child's begin
    const uint8_t* end_{nullptr};    // the parent's end
    uint64_t remaining_{0};    // raw children left; indefinite ends at a break
    detail::item_head head_;
    const uint8_t* content_{nullptr};
    cbor_item key_;

    friend class map_view;
public:
    using value_type = std::pair<cbor_item,cbor_item>;
    using reference = value_type;
    using pointer = void;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::input_iterator_tag;

    map_iterator() noexcept = default;
    map_iterator(const map_iterator& other) = default;
    map_iterator& operator=(const map_iterator& other) = default;

    reference operator*() const noexcept
    {
        assert(pos_ != nullptr);
        return reference{key_, detail::item_access::make(
            pos_, static_cast<std::size_t>(next_ - pos_),
            head_.major_type, head_.additional_info, head_.value, content_)};
    }

    map_iterator& operator++()
    {
        advance();
        if (pos_ != nullptr)
        {
            key_ = detail::item_access::make(
                pos_, static_cast<std::size_t>(next_ - pos_),
                head_.major_type, head_.additional_info, head_.value, content_);
            advance();
        }
        return *this;
    }

    map_iterator operator++(int)
    {
        map_iterator temp = *this;
        advance();
        if (pos_ != nullptr)
        {
            key_ = detail::item_access::make(
                pos_, static_cast<std::size_t>(next_ - pos_),
                head_.major_type, head_.additional_info, head_.value, content_);
            advance();
        }
        return temp;
    }

    friend bool operator==(const map_iterator& a, const map_iterator& b) noexcept
    {
        return a.pos_ == b.pos_;
    }

    friend bool operator!=(const map_iterator& a, const map_iterator& b) noexcept
    {
        return a.pos_ != b.pos_;
    }

private:
    friend class map_view;

    map_iterator(const uint8_t* first, const uint8_t* end, uint64_t remaining)
        : pos_(nullptr), next_(first), end_(end), remaining_(remaining), content_(nullptr)
    {
        advance();
        key_ = detail::item_access::make(
            pos_, static_cast<std::size_t>(next_ - pos_),
            head_.major_type, head_.additional_info, head_.value, content_);
        advance();
    }

    void advance()
    {
        pos_ = next_;
        if (remaining_ == detail::indefinite_array_marker)
        {
            if (*pos_ == 0xff)
            {
                pos_ = nullptr;
                return;
            }
        }
        else if (remaining_ == 0)
        {
            pos_ = nullptr;
            return;
        }
        else
        {
            --remaining_;
        }

        const uint8_t* p = pos_;
        auto head_result = detail::read_value_head(p, end_);
        assert(head_result);
        head_ = *head_result;
        content_ = p;
        next_ = remaining_ == 0 ? end_ : detail::skip_checked(p, end_, head_);
    }
};

class cbor_item::map_view
{
    const uint8_t* first_{nullptr};
    const uint8_t* end_{nullptr};
    uint64_t remaining_{0};
public:
    using value_type = std::pair<cbor_item,cbor_item>;
    using reference = value_type;
    using iterator = map_iterator;
    using const_iterator = map_iterator;

    map_iterator begin() const
    {
        return first_ == nullptr ? map_iterator() : map_iterator(first_, end_, remaining_);
    }

    map_iterator end() const noexcept
    {
        return map_iterator();
    }

    bool empty() const noexcept
    {
        return first_ == nullptr ||
            (remaining_ == detail::indefinite_array_marker
                ? *first_ == 0xff : remaining_ == 0);
    }

    access_result<cbor_item> at(const char* key) const
    {
        return at(jsoncons::string_view(key));
    }

    template <typename StringViewLike,typename std::enable_if<ext_traits::is_string_view_like<StringViewLike>::value
        && std::is_same<typename StringViewLike::value_type,char>::value, int>::type = 0>
    access_result<cbor_item> at(StringViewLike key) const;

    template <typename UnsignedInteger,typename std::enable_if<ext_traits::is_unsigned_integer<UnsignedInteger>::value, 
        int>::type = 0>
    access_result<cbor_item> at(UnsignedInteger key) const;

    iterator find(const char* key) const
    {
        return find(jsoncons::string_view(key));
    }

    iterator find(iterator hint, const char* key) const
    {
        return find(hint, jsoncons::string_view(key));
    }

    template <typename StringViewLike,typename std::enable_if<ext_traits::is_string_view_like<StringViewLike>::value
        && std::is_same<typename StringViewLike::value_type,char>::value, int>::type = 0>
    iterator find(StringViewLike key) const;

    template <typename StringViewLike,typename std::enable_if<ext_traits::is_string_view_like<StringViewLike>::value
        && std::is_same<typename StringViewLike::value_type,char>::value, int>::type = 0>
    iterator find(iterator hint, StringViewLike key) const;

    template <typename UnsignedInteger,typename std::enable_if<ext_traits::is_unsigned_integer<UnsignedInteger>::value, 
        int>::type = 0>
    iterator find(UnsignedInteger key) const;

    template <typename UnsignedInteger,typename std::enable_if<ext_traits::is_unsigned_integer<UnsignedInteger>::value, 
        int>::type = 0>
    iterator find(iterator hint, UnsignedInteger key) const;

private:
    friend class cbor_item;
    map_view(const uint8_t* first, const uint8_t* end, uint64_t remaining) noexcept
        : first_(first), end_(end), remaining_(remaining)
    {
    }
};

inline cbor_item::child_view cbor_item::children() const noexcept
{
    const uint8_t* const end = data_ + size_;
    if (cbor::is_container(major_type_))
    {
        if (indefinite())
        {
            return child_view(content_, end, detail::indefinite_array_marker);
        }
        const bool is_map = major_type_ == cbor::cbor_major_type::map;
        return child_view(content_, end, is_map ? 2 * value_ : value_);
    }
    if (cbor::is_string(major_type_))
    {
        if (indefinite())
        {
            return child_view(content_, end, detail::indefinite_array_marker);
        }
    }
    return child_view(nullptr, nullptr, 0);
}

inline cbor_item::map_view cbor_item::as_map() const noexcept
{
    const uint8_t* const end = data_ + size_;
    if (major_type_ == cbor::cbor_major_type::map)
    {
        if (indefinite())
        {
            return map_view(content_, end, detail::indefinite_array_marker);
        }
        const bool is_map = major_type_ == cbor::cbor_major_type::map;
        return map_view(content_, end, is_map ? 2 * value_ : value_);
    }
    return map_view(nullptr, nullptr, 0);
}

inline std::size_t cbor_item::content_size() const noexcept
{
    if (!indefinite())
    {
        return static_cast<std::size_t>(value_);
    }
    std::size_t size = 0;
    for (const auto chunk : children())
    {
        size += static_cast<std::size_t>(chunk.value_);
    }
    return size;
}

inline void cbor_item::copy_content(uint8_t* out) const noexcept
{
    if (!indefinite())
    {
        if (value_ != 0)
        {
            std::memcpy(out, content_, static_cast<std::size_t>(value_));
        }
        return;
    }
    for (const cbor_item chunk : children())
    {
        chunk.copy_content(out);
        out += static_cast<std::size_t>(chunk.value_);
    }
}

// Access functions

access_result<uint64_t> cbor_item::get_uint64() const noexcept
{
    using result_type = access_result<uint64_t>;
    if (major_type_ != cbor::cbor_major_type::unsigned_integer)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    return result_type{value_};
}

access_result<int64_t> cbor_item::get_int64() const noexcept
{
    using result_type = access_result<int64_t>;
    const uint64_t int64_max = static_cast<uint64_t>((std::numeric_limits<int64_t>::max)());
    if (major_type_ == cbor::cbor_major_type::unsigned_integer)
    {
        if (value_ <= int64_max)
        {
            return result_type{static_cast<int64_t>(value_)};
        }
        else
        {
            return result_type(jsoncons::unexpect, access_errc::result_out_of_range, content_);
        }
    }
    if (major_type_ == cbor::cbor_major_type::negative_integer)
    {
        if (value_ <= int64_max)
        {
            return result_type{-1 - static_cast<int64_t>(value_)};
        }
        else
        {
            return result_type(jsoncons::unexpect, access_errc::result_out_of_range, content_);
        }
    }
    return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
}

access_result<bool> cbor_item::get_bool() const noexcept
{
    using result_type = access_result<bool>;

    if (type() != cbor_type::boolean)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }        
    return additional_info_ == 21;
}
 
access_result<double> cbor_item::get_double() const noexcept
{
    using result_type = access_result<double>;

    if (major_type_ != cbor::cbor_major_type::simple)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    switch (additional_info_)
    {
        case 25:
            return binary::decode_half(static_cast<uint16_t>(value_));
        case 26:
        {
            const uint32_t bits = static_cast<uint32_t>(value_);
            float single;
            std::memcpy(&single, &bits, sizeof single);
            return result_type{single};
        }
        case 27:
        {
            const uint64_t bits = value_;
            double value;
            std::memcpy(&value, &bits, sizeof value);
            return result_type{value};
        }
        default:
            return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
}
 
access_result<float> cbor_item::get_float() const noexcept
{
    using result_type = access_result<float>;

    if (major_type_ != cbor::cbor_major_type::simple)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    switch (additional_info_)
    {
        case 25:
            return result_type{static_cast<float>(binary::decode_half(static_cast<uint16_t>(value_)))};
        case 26:
        {
            const uint32_t bits = static_cast<uint32_t>(value_);
            float single;
            std::memcpy(&single, &bits, sizeof single);
            return result_type{single};
        }
        default:
            return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
}
 
access_result<jsoncons::string_view> cbor_item::get_string() const noexcept
{
    using result_type = access_result<jsoncons::string_view>;
    if (major_type_ != cbor::cbor_major_type::text_string)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    if (indefinite())
    {
        return result_type(jsoncons::unexpect, access_errc::non_contiguous, content_);
    }
    const char* s = reinterpret_cast<const char*>(content_);
    std::size_t length = static_cast<std::size_t>(value_);

    return result_type{jsoncons::in_place, s, length};
}
 
access_result<jsoncons::span<const uint8_t>> cbor_item::get_byte_string() const noexcept
{
    using result_type = access_result<span<const uint8_t>>;
    if (major_type_ != cbor::cbor_major_type::byte_string)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    if (indefinite())
    {
        return result_type(jsoncons::unexpect, access_errc::non_contiguous, content_);
    }
    return result_type{jsoncons::in_place, content_, static_cast<std::size_t>(value_)};
}

template <typename StringLike,
    typename std::enable_if<
        ext_traits::is_string_like<StringLike>::value &&
        ext_traits::is_narrow_char<
            typename StringLike::value_type>::value, int>::type>
access_result<void>
cbor_item::copy_string(StringLike& dest) const
{
    using char_type = typename StringLike::value_type;
    using size_type = typename StringLike::size_type;
    using result_type = access_result<void>;

    if (major_type_ != cbor::cbor_major_type::text_string)
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch, content_);
    }

    if (indefinite())
    {
        std::size_t length = 0;

        for (const cbor_item chunk : children())
        {
            auto r = chunk.get_string();
            if (!r)
            {
                return result_type(jsoncons::unexpect, r.error());
            }
            length += r->size();
        }

        if (JSONCONS_UNLIKELY(!length_fits<size_type>(length)))
        {
            return result_type(jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_);
        }

        dest.resize(static_cast<size_type>(length));

        if (length > 0)
        {
            char_type* p = &dest[0];
            std::size_t pos = 0;

            for (const cbor_item chunk : children())
            {
                auto r = chunk.get_string();
                assert(r);

                auto sv = *r;
                if (!sv.empty())
                {
                    std::memcpy(p + pos, sv.data(), sv.size());
                    pos += sv.size();
                }
            }

            assert(pos == length);
        }
    }
    else
    {
        auto r = get_string();
        if (!r)
        {
            return result_type(jsoncons::unexpect, r.error());
        }

        auto sv = *r;

        if (JSONCONS_UNLIKELY(!length_fits<size_type>(sv.size())))
        {
            return result_type(jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_);
        }

        dest.resize(static_cast<size_type>(sv.size()));

        if (!sv.empty())
        {
            std::memcpy(&dest[0], sv.data(), sv.size());
        }
    }

    return result_type{};
}

template <typename ByteStringLike,typename std::enable_if<!ext_traits::is_string_like<ByteStringLike>::value && ext_traits::is_byte_string_like<ByteStringLike>::value, int>::type>
access_result<void> cbor_item::copy_byte_string(ByteStringLike& dest) const
{
    using byte_type = typename ByteStringLike::value_type;
    using size_type = typename ByteStringLike::size_type;
    using result_type = access_result<void>;
    if (major_type_ != cbor::cbor_major_type::byte_string)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }

    if (indefinite())
    {
        std::size_t length = 0;
        for (const cbor_item chunk : children())
        {
            auto r = chunk.get_byte_string();
            if (!r)
            {
                return result_type(jsoncons::unexpect, r.error());
            }
            length += (*r).size();
        }
        if (JSONCONS_UNLIKELY(!length_fits<size_type>(length)))
        {
            return result_type(jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_);
        }
        dest.resize(length);
        if (length > 0)
        {
            std::size_t pos = 0;
            for (const cbor_item chunk : children())
            {
                auto r = chunk.get_byte_string();
                if (!r)
                {
                    return result_type(jsoncons::unexpect, r.error());
                }
                auto bsv = *r;
                std::memcpy((dest.data() + pos), reinterpret_cast<const byte_type*>(bsv.data()), bsv.size());
                pos += bsv.size();
            }
        }
    }
    else
    {
        auto r = get_byte_string();
        if (!r)
        {
            return result_type(jsoncons::unexpect, r.error());
        }
        auto bsv = *r;
        if (JSONCONS_UNLIKELY(!length_fits<size_type>(bsv.size())))
        {
            return result_type(jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_);
        }
        dest.resize(bsv.size());
        if (!bsv.empty())
        {
            std::memcpy(dest.data(), reinterpret_cast<const byte_type*>(bsv.data()), bsv.size());
        }
    }

    return result_type{};
}

template <typename ResizableArray,
          typename std::enable_if<
              ext_traits::is_resizable_array<ResizableArray>::value &&
              ext_traits::is_fixed_width_unsigned_integer_up_to_64<
                  typename ResizableArray::value_type>::value,
              int>::type>
access_result<void>
cbor_item::copy_typed_array(ResizableArray& dest) const
{
    using value_type = typename ResizableArray::value_type;
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(type() != cbor_type::typed_array))
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch, content_);
    }

    const auto tags = reverse_tags();
    if (tags.empty())
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch, content_);
    }
    const uint64_t tag = tags.front();
    const typed_array_type element_type = typed_array_element_type(tag);
    const std::size_t element_size = typed_array_element_size(tag);

    if (is_signed_integer(element_type) &&
        element_size <= sizeof(value_type))
    {
        auto r = check_typed_array_msb_clear(tag);
        if (!r)
        {
            return r;
        }

        if (element_size == sizeof(value_type))
        {
            return copy_typed_array_same_width(tag, dest);
        }

        switch (element_type)
        {
            case typed_array_type::int8:
                return copy_typed_array_widen<int8_t>(
                    tag, dest, identity_transform{});
            case typed_array_type::int16:
                return copy_typed_array_widen<int16_t>(
                    tag, dest, identity_transform{});
            case typed_array_type::int32:
                return copy_typed_array_widen<int32_t>(
                    tag, dest, identity_transform{});
            default:
                break;
        }
    }
    if (!is_unsigned_integer(element_type))
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch, content_);
    }

    if (element_size == sizeof(value_type))
    {
        return copy_typed_array_same_width(tag, dest);
    }

    if (element_size < sizeof(value_type))
    {
        switch (element_type)
        {
            case typed_array_type::uint8:
                return copy_typed_array_widen<uint8_t>(
                    tag, dest, identity_transform{});

            case typed_array_type::uint16:
                return copy_typed_array_widen<uint16_t>(
                    tag, dest, identity_transform{});

            case typed_array_type::uint32:
                return copy_typed_array_widen<uint32_t>(
                    tag, dest, identity_transform{});

            default:
                break;
        }
    }

    return result_type(jsoncons::unexpect,
                       access_errc::type_mismatch, content_);
}

template <typename ResizableArray,typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value  &&
        ext_traits::is_fixed_width_signed_integer_up_to_64<typename ResizableArray::value_type>::value, int>::type>
access_result<void> cbor_item::copy_typed_array(ResizableArray& dest) const
{
    using value_type = typename ResizableArray::value_type;
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(type() != cbor_type::typed_array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    const auto tags = reverse_tags();

    if (tags.empty())
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch, content_);
    }

    const uint64_t tag = tags.front();
    const typed_array_type element_type = typed_array_element_type(tag);
    const std::size_t element_size = typed_array_element_size(tag);

    if (is_unsigned_integer(element_type))
    {
        if (element_size < sizeof(value_type))
        {
            switch (element_type)
            {
                case typed_array_type::uint8:
                    return copy_typed_array_widen<uint8_t>(
                        tag, dest, identity_transform{});
                case typed_array_type::uint16:
                    return copy_typed_array_widen<uint16_t>(
                        tag, dest, identity_transform{});
                case typed_array_type::uint32:
                    return copy_typed_array_widen<uint32_t>(
                        tag, dest, identity_transform{});
                default:
                    break;
            }
        }
        else if (element_size == sizeof(value_type))
        {
            auto r = check_typed_array_msb_clear(tag);
            if (!r)
            {
                return r;
            }
            return copy_typed_array_same_width(tag, dest);
        }

        return result_type{jsoncons::unexpect,
                           access_errc::type_mismatch, content_};
    }

    if (!is_signed_integer(element_type))
    {
        return result_type{jsoncons::unexpect,
                           access_errc::type_mismatch, content_};
    }
    if (element_size == sizeof(value_type))
    {
        return copy_typed_array_same_width(tag, dest);
    }
    if (element_size < sizeof(value_type))
    {
        switch (element_type)
        {
            case typed_array_type::int8:
                return copy_typed_array_widen<int8_t>(
                    tag, dest, identity_transform{});

            case typed_array_type::int16:
                return copy_typed_array_widen<int16_t>(
                    tag, dest, identity_transform{});

            case typed_array_type::int32:
                return copy_typed_array_widen<int32_t>(
                    tag, dest, identity_transform{});

            default:
                break;
        }
    }
    return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
}

template <typename ResizableArray, typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value &&
    std::is_floating_point<typename ResizableArray::value_type>::value && 
    sizeof(typename ResizableArray::value_type) <= sizeof(uint64_t), int>::type>
access_result<void> cbor_item::copy_typed_array(ResizableArray& dest) const
{
    using value_type = typename ResizableArray::value_type;
    using result_type = access_result<void>;

    static_assert(std::numeric_limits<value_type>::is_iec559, "floating point must have an IEEE 754 binary32 representation");

    if (JSONCONS_UNLIKELY(type() != cbor_type::typed_array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }
    const auto tags = reverse_tags();

    if (tags.empty())
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch, content_);
    }

    const uint64_t tag = tags.front();
    const typed_array_type element_type = typed_array_element_type(tag);

    if (element_type == typed_array_type::float16)
    {
        return copy_typed_array_widen<uint16_t>(tag,dest,
            [](uint16_t bits) noexcept
            {
                return binary::decode_half(bits);
            });
    }
    else if (element_type == typed_array_type::float32 || element_type == typed_array_type::float64)
    {
        if (typed_array_element_size(tag) == sizeof(value_type))
        {
            return copy_typed_array_same_width(tag,dest);
        }
        else if (element_type == typed_array_type::float32)
        {
            return copy_typed_array_widen<uint32_t>(tag,dest,
                [](uint32_t bits) noexcept
                {
                    float value;
                    std::memcpy(&value, &bits, sizeof(value));
                    return value;
                });
        }
        else
        {
            return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
        }
    }
    else
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
}

template <typename ResizableArray,typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value && 
    std::is_trivially_copyable<typename ResizableArray::value_type>::value && 
    sizeof(typename ResizableArray::value_type) == sizeof(uint64_t)*2, int>::type>
access_result<void> cbor_item::copy_typed_array(ResizableArray& dest) const
{
    using value_type = typename ResizableArray::value_type;
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(type() != cbor_type::typed_array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    const auto tags = reverse_tags();

    if (tags.empty())
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch, content_);
    }

    const uint64_t tag = tags.front();
    const typed_array_type element_type = typed_array_element_type(tag);
    if (element_type != typed_array_type::float128)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    if (typed_array_element_size(tag) != sizeof(value_type))
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    return copy_typed_array_same_width(tag, dest);
}

inline access_result<void>
cbor_item::check_typed_array_msb_clear(uint64_t tag) const
{
    using result_type = access_result<void>;

    const std::size_t element_size = typed_array_element_size(tag);
    const auto e = typed_array_endian(tag);

    assert(element_size != 0);

    std::size_t next_msb =
        e == endian::little ? element_size - 1 : 0;

    if (indefinite())
    {
        std::size_t byte_length = 0;
        bool in_range = true;

        for (auto child : children())
        {
            auto bytes = child.get_byte_string();
            assert(bytes);

            byte_length += bytes->size();

            if (in_range)
            {
                in_range = check_msb_clear(
                    *bytes, element_size, next_msb);
            }
        }

        if (JSONCONS_UNLIKELY(byte_length % element_size != 0))
        {
            return result_type{jsoncons::unexpect,
                               access_errc::type_mismatch, content_};
        }

        if (JSONCONS_UNLIKELY(!in_range))
        {
            return result_type{jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_};
        }
    }
    else
    {
        auto bytes = get_byte_string();
        assert(bytes);

        if (JSONCONS_UNLIKELY(bytes->size() % element_size != 0))
        {
            return result_type{jsoncons::unexpect,
                               access_errc::type_mismatch, content_};
        }

        if (JSONCONS_UNLIKELY(!check_msb_clear(
                *bytes, element_size, next_msb)))
        {
            return result_type{jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_};
        }
    }

    return result_type{};
}

template <typename T, typename ResizableArray, typename Transform,
          typename std::enable_if<
              ext_traits::is_resizable_array<ResizableArray>::value,
              int>::type>
access_result<void>
cbor_item::copy_typed_array_widen(uint64_t tag,
    ResizableArray& dest,
    Transform transform) const
{
    using value_type = typename ResizableArray::value_type;
    using size_type = typename ResizableArray::size_type;
    using result_type = access_result<void>;

    static_assert(sizeof(value_type) >= sizeof(T),
                  "Destination element type is too small");

    const jsoncons::endian e = typed_array_endian(tag);

    std::size_t byte_length = 0;
    jsoncons::span<const uint8_t> bstr;

    if (indefinite())
    {
        for (const cbor_item chunk : children())
        {
            auto r = chunk.get_byte_string();
            if (!r)
            {
                return result_type(jsoncons::unexpect, r.error());
            }
            byte_length += r->size();
        }
    }
    else
    {
        auto r = get_byte_string();
        if (!r)
        {
            return result_type(jsoncons::unexpect, r.error());
        }

        bstr = *r;
        byte_length = bstr.size();
    }

    if (byte_length % sizeof(T) != 0)
    {
        return result_type(jsoncons::unexpect,
                           access_errc::type_mismatch,
                           content_);
    }

    const std::size_t size = byte_length / sizeof(T);

    if (JSONCONS_UNLIKELY(!length_fits<size_type>(size)))
    {
        return result_type(jsoncons::unexpect,
                           access_errc::result_out_of_range,
                           content_);
    }
    dest.resize(size);

    if (size == 0)
    {
        return result_type{};
    }

    const unsigned char* source;

    if (indefinite())
    {
        // Use the trailing bytes of the destination as working storage.
        const std::size_t offset =
            (sizeof(value_type) - sizeof(T)) * size;

        auto work =
            reinterpret_cast<unsigned char*>(dest.data()) + offset;

        std::size_t pos = 0;

        for (const cbor_item chunk : children())
        {
            auto r = chunk.get_byte_string();
            assert(r.has_value());

            if (!r->empty())
            {
                std::memcpy(work + pos, r->data(), r->size());
                pos += r->size();
            }
        }

        assert(pos == byte_length);

        source = work;
    }
    else
    {
        source = reinterpret_cast<const unsigned char*>(bstr.data());
    }

    // Decode the elements directly into the destination.
    for (std::size_t i = 0; i < size; ++i)
    {
        T bits;

        std::memcpy(&bits,
                    source + i * sizeof(T),
                    sizeof(T));

        if (e != jsoncons::endian::native)
        {
            bits = binary::byte_swap<T>(bits);
        }

        dest[i] = static_cast<value_type>(transform(bits));
    }

    return result_type{};
}

template <typename ResizableArray,typename std::enable_if<ext_traits::is_resizable_array<ResizableArray>::value, int>::type>
access_result<void> cbor_item::copy_typed_array_same_width(uint64_t tag, ResizableArray& dest) const
{
    using value_type = typename ResizableArray::value_type;
    using size_type = typename ResizableArray::size_type;
    using result_type = access_result<void>;

    jsoncons::endian e = typed_array_endian(tag);

    if (indefinite())
    {
        std::size_t byte_length = 0;
        for (const cbor_item chunk : children())
        {
            auto r = chunk.get_byte_string();
            if (!r)
            {
                return result_type(jsoncons::unexpect, r.error());
            }
            byte_length += (*r).size();
        }
        if (byte_length % sizeof(value_type) != 0)
        {
            return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
        }
        std::size_t size = byte_length/sizeof(value_type); 
        if (JSONCONS_UNLIKELY(!length_fits<size_type>(size)))
        {
            return result_type(jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_);
        }
        dest.resize(size);
        if (size > 0)
        {
            std::size_t pos = 0;
            for (const cbor_item chunk : children())
            {
                auto r = chunk.get_byte_string();
                if (!r)
                {
                    return result_type(jsoncons::unexpect, r.error());
                }
                auto bstr = *r;
                std::memcpy((reinterpret_cast<char*>(dest.data()) + pos), bstr.data(), bstr.size());
                pos += bstr.size();
            }
            if (e != jsoncons::endian::native)
            {
                for (std::size_t i = 0; i < dest.size(); ++i)
                {
                    dest[i] = binary::byte_swap<value_type>(dest[i]);
                }
            }
        }
    }
    else
    {
        auto r = get_byte_string();
        if (!r)
        {
            return result_type(jsoncons::unexpect, r.error());
        }
        std::size_t byte_length = (*r).size();

        if (byte_length % sizeof(value_type) != 0)
        {
            return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
        }
        std::size_t size = byte_length/sizeof(value_type); 
        if (JSONCONS_UNLIKELY(!length_fits<size_type>(size)))
        {
            return result_type(jsoncons::unexpect,
                               access_errc::result_out_of_range,
                               content_);
        }
        dest.resize(size);
        memcpy(reinterpret_cast<char*>(dest.data()), (*r).data(), byte_length);
        if (e != jsoncons::endian::native)
        {
            for (std::size_t i = 0; i < dest.size(); ++i)
            {
                dest[i] = binary::byte_swap<value_type>(dest[i]);
            }
        }
    }

    return result_type{};
}

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
    ext_traits::has_nothrow_clear<BackInsertable>::value &&
    std::is_floating_point<typename BackInsertable::value_type>::value && 
    sizeof(typename BackInsertable::value_type) == sizeof(double), int>::type>
access_result<void> cbor_item::copy_array(BackInsertable& dest) const
{
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    dest.clear();
    if (!indefinite() && length_fits<typename BackInsertable::size_type>(argument()))
    {
        reserve_if_supported(dest, static_cast<typename BackInsertable::size_type>(argument()));
    }
    for (auto child : children())
    {
        auto result = child.get_double();
        if (!result)
        {
            return result_type{jsoncons::unexpect, result.error()};
        }
        dest.push_back(*result);
    }

    return result_type{};
}

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
    ext_traits::has_nothrow_clear<BackInsertable>::value &&
    std::is_floating_point<typename BackInsertable::value_type>::value && 
    sizeof(typename BackInsertable::value_type) == sizeof(float), int>::type>
access_result<void> cbor_item::copy_array(BackInsertable& dest) const
{
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    for (auto child : children())
    {
        auto result = child.get_float();
        if (!result)
        {
            return result_type{jsoncons::unexpect, result.error()};
        }
        dest.push_back(*result);
    }

    return result_type{};
}

// Integer

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_unsigned_integer<typename BackInsertable::value_type>::value &&
        sizeof(typename BackInsertable::value_type) >= sizeof(uint64_t), int>::type>
access_result<void> cbor_item::copy_array(BackInsertable& dest) const
{
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    for (auto child : children())
    {
        auto result = child.get_uint64();
        if (!result)
        {
            return result_type{jsoncons::unexpect, result.error()};
        }
        dest.push_back(*result);
    }

    return result_type{};
}

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_unsigned_integer<typename BackInsertable::value_type>::value &&
        sizeof(typename BackInsertable::value_type) < sizeof(uint64_t), int>::type>
access_result<void> cbor_item::copy_array(BackInsertable& dest) const
{
    using value_type = typename BackInsertable::value_type;
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    for (auto child : children())
    {
        auto result = child.get_uint64();
        if (!result)
        {
            return result_type{jsoncons::unexpect, result.error()};
        }
        auto val = *result;
        if (val > static_cast<uint64_t>((std::numeric_limits<value_type>::max)()))
        {
            return result_type{jsoncons::unexpect, access_errc::result_out_of_range, content_};
        }
        dest.push_back(static_cast<value_type>(val));
    }

    return result_type{};
}

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_signed_integer<typename BackInsertable::value_type>::value &&
        sizeof(typename BackInsertable::value_type) <= sizeof(int64_t), int>::type>
access_result<void> cbor_item::copy_array(BackInsertable& dest) const
{
    using value_type = typename BackInsertable::value_type;
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    for (auto child : children())
    {
        auto result = child.get_int64();
        if (!result)
        {
            return result_type{jsoncons::unexpect, result.error()};
        }
        auto val = *result;
        if (val < static_cast<int64_t>((std::numeric_limits<value_type>::min)()) ||
            val > static_cast<int64_t>((std::numeric_limits<value_type>::max)()))
        {
            return result_type{jsoncons::unexpect, access_errc::result_out_of_range, content_};
        }
        dest.push_back(static_cast<value_type>(val));
    }

    return result_type{};
}

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
        ext_traits::has_nothrow_clear<BackInsertable>::value &&
        ext_traits::is_signed_integer<typename BackInsertable::value_type>::value &&
        sizeof(int64_t) < sizeof(typename BackInsertable::value_type), int>::type>
access_result<void> cbor_item::copy_array(BackInsertable& dest) const
{
    using value_type = typename BackInsertable::value_type;
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    for (auto child : children())
    {
        auto integer_result = child.get_full_integer();
        if (!integer_result)
        {
            return result_type{jsoncons::unexpect, integer_result.error()};
        }
        value_type big = (*integer_result).argument;
        if ((*integer_result).is_negative)
        {
            big = -1 - big;  
        }
        dest.push_back(big);
    }

    return result_type{};
}

template <typename BackInsertable,typename std::enable_if<ext_traits::is_back_insertable<BackInsertable>::value &&
    ext_traits::has_nothrow_clear<BackInsertable>::value &&
    std::is_same<typename BackInsertable::value_type,bool>::value, int>::type>
access_result<void> cbor_item::copy_array(BackInsertable& dest) const
{
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    dest.clear();
    if (!indefinite() && length_fits<typename BackInsertable::size_type>(argument()))
    {
        reserve_if_supported(dest, static_cast<typename BackInsertable::size_type>(argument()));
    }
    for (auto child : children())
    {
        auto result = child.get_bool();
        if (!result)
        {
            return result_type{jsoncons::unexpect, result.error()};
        }
        dest.push_back(*result);
    }

    return result_type{};
}

template <typename BackEmplaceable,typename std::enable_if<ext_traits::is_back_emplaceable<BackEmplaceable>::value &&
    ext_traits::has_nothrow_clear<BackEmplaceable>::value &&
    ext_traits::has_mutable_back<BackEmplaceable>::value &&
    ext_traits::is_string_like<typename BackEmplaceable::value_type>::value &&
    jsoncons::ext_traits::is_narrow_char<typename BackEmplaceable::value_type::value_type>::value, int>::type>
access_result<void> cbor_item::copy_array(BackEmplaceable& dest) const
{
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    dest.clear();
    if (!indefinite() && length_fits<typename BackEmplaceable::size_type>(argument()))
    {
        reserve_if_supported(dest, static_cast<typename BackEmplaceable::size_type>(argument()));
    }

    for (auto child : children())
    {
        dest.emplace_back();
        auto r = child.copy_string(dest.back());
        if (!r)
        {
            return r;
        }
    }

    return result_type{};
}

template <typename BackEmplaceable,typename std::enable_if<ext_traits::is_back_emplaceable<BackEmplaceable>::value &&
    ext_traits::has_nothrow_clear<BackEmplaceable>::value &&
    ext_traits::has_mutable_back<BackEmplaceable>::value &&
    ext_traits::is_byte_string_like<typename BackEmplaceable::value_type>::value, int>::type>
access_result<void> cbor_item::copy_array(BackEmplaceable& dest) const
{
    using result_type = access_result<void>;

    if (JSONCONS_UNLIKELY(major_type() != cbor_major_type::array))
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, content_};
    }

    dest.clear();
    if (!indefinite() && length_fits<typename BackEmplaceable::size_type>(argument()))
    {
        reserve_if_supported(dest, static_cast<typename BackEmplaceable::size_type>(argument()));
    }

    for (auto child : children())
    {
        dest.emplace_back();
        auto r = child.copy_byte_string(dest.back());
        if (!r)
        {
            return r;
        }
    }

    return result_type{};
}

template <typename StringViewLike,typename std::enable_if<ext_traits::is_string_view_like<StringViewLike>::value
    && std::is_same<typename StringViewLike::value_type,char>::value, int>::type>
access_result<cbor_item> cbor_item::map_view::at(StringViewLike key) const
{
    using result_type = access_result<cbor_item>;

    const auto last = end();
    for (auto it = begin(); it != last; ++it)
    {
        auto sv_result = (*it).first.get_string();
        if (sv_result)
        {
            if (*sv_result == key)
            {
                return result_type{(*it).second};
            }
        }
    }

    return result_type(jsoncons::unexpect, access_errc::key_not_found, first_);
}

template <typename UnsignedInteger,typename std::enable_if<ext_traits::is_unsigned_integer<UnsignedInteger>::value, 
    int>::type>
access_result<cbor_item> cbor_item::map_view::at(UnsignedInteger key) const
{
    using result_type = access_result<cbor_item>;

    const auto last = end();
    for (auto it = begin(); it != last; ++it)
    {
        auto u_result = (*it).first.get_uint64();
        if (u_result)
        {
            if (*u_result == key)
            {
                return result_type{(*it).second};
            }
        }
    }

    return result_type(jsoncons::unexpect, access_errc::key_not_found, first_);
}

template <typename StringViewLike,typename std::enable_if<ext_traits::is_string_view_like<StringViewLike>::value
    && std::is_same<typename StringViewLike::value_type,char>::value, int>::type>
cbor_item::map_view::iterator cbor_item::map_view::find(StringViewLike key) const
{
    const auto last = end();
    for (auto it = begin(); it != last; ++it)
    {
        auto sv_result = (*it).first.get_string();
        if (sv_result)
        {
            if (*sv_result == key)
            { 
                return it;
            }
        }
    }

    return last;
}

template <typename UnsignedInteger,typename std::enable_if<ext_traits::is_unsigned_integer<UnsignedInteger>::value, 
    int>::type>
cbor_item::map_view::iterator cbor_item::map_view::find(UnsignedInteger key) const
{
    const auto last = end();
    for (auto it = begin(); it != last; ++it)
    {
        auto u_result = (*it).first.get_uint64();
        if (u_result)
        {
            if (*u_result == key)
            {
                return it;
            }
        }
    }

    return last;
}

template <typename StringViewLike,typename std::enable_if<ext_traits::is_string_view_like<StringViewLike>::value
    && std::is_same<typename StringViewLike::value_type,char>::value, int>::type>
cbor_item::map_view::iterator cbor_item::map_view::find(cbor_item::map_view::iterator hint, StringViewLike key) const
{
    const auto last = end();
    for (auto it = hint; it != last; ++it)
    {
        auto sv_result = (*it).first.get_string();
        if (sv_result)
        {
            if (*sv_result == key)
            { 
                return it;
            }
        }
    }
    for (auto it = begin(); it != hint; ++it)
    {
        auto sv_result = (*it).first.get_string();
        if (sv_result)
        {
            if (*sv_result == key)
            { 
                return it;
            }
        }
    }

    return last;
}

template <typename UnsignedInteger,typename std::enable_if<ext_traits::is_unsigned_integer<UnsignedInteger>::value, 
    int>::type>
cbor_item::map_view::iterator cbor_item::map_view::find(cbor_item::map_view::iterator hint, UnsignedInteger key) const
{
    const auto last = end();
    for (auto it = hint; it != last; ++it)
    {
        auto u_result = (*it).first.get_uint64();
        if (u_result)
        {
            if (*u_result == key)
            {
                return it;
            }
        }
    }
    for (auto it = begin(); it != hint; ++it)
    {
        auto u_result = (*it).first.get_uint64();
        if (u_result)
        {
            if (*u_result == key)
            {
                return it;
            }
        }
    }

    return last;
}

access_result<cbor_item::decimal_fraction> cbor_item::get_decimal_fraction() const noexcept
{
    using value_type = cbor_item::decimal_fraction;
    using result_type = access_result<value_type>;
    if (!(major_type_ == cbor::cbor_major_type::array && value_ == 2))
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }

    const auto tags = reverse_tags();
    if (tags.empty())
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const uint64_t tag = tags.front();

    if (tag != 4)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }

    std::int64_t exponent{};
    cbor_item mantissa{};

    std::size_t index = 0;
    for (auto child : children())
    {
        if (index == 0)
        {
            auto r = child.get_int64();
            if (!r)
            {
                return result_type(jsoncons::unexpect, r.error());
            }
            exponent = *r;
        }
        if (index == 1)
        {
            if (child.major_type() == cbor_major_type::byte_string)
            {
                const auto child_tags = child.reverse_tags();
                if (child_tags.empty())
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, child.content_);
                }
                const uint64_t child_tag = child_tags.front();

                if (!(child_tag == 2 || child_tag == 3))
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
                }
            }
            else if (!child.is_integer())
            {
                return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
            }
            mantissa = child;
        }
        ++index;
    }

    return result_type{value_type{exponent, mantissa}};
}

access_result<cbor_item::decimal_fraction_full_exp> cbor_item::get_decimal_fraction_full_exp() const noexcept
{
    using value_type = cbor_item::decimal_fraction_full_exp;
    using result_type = access_result<value_type>;
    if (!(major_type_ == cbor::cbor_major_type::array && value_ == 2))
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const auto tags = reverse_tags();
    if (tags.empty())
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const uint64_t tag = tags.front();

    if (tag != 4)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }

    full_integer exponent{};
    cbor_item mantissa{};

    std::size_t index = 0;
    for (auto child : children())
    {
        if (index == 0)
        {
            auto r = child.get_full_integer();
            if (!r)
            {
                return result_type(jsoncons::unexpect, r.error());
            }
            exponent = *r;
        }
        if (index == 1)
        {
            if (child.major_type() == cbor_major_type::byte_string)
            {
                const auto child_tags = child.reverse_tags();
                if (child_tags.empty())
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, child.content_);
                }
                const uint64_t child_tag = child_tags.front();

                if (!(child_tag == 2 || child_tag == 3))
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
                }
            }
            else if (!child.is_integer())
            {
                return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
            }
            mantissa = child;
        }
        ++index;
    }

    return result_type{value_type{exponent, mantissa}};
}

access_result<cbor_item::bigfloat> cbor_item::get_bigfloat() const noexcept
{
    using value_type = cbor_item::bigfloat;
    using result_type = access_result<value_type>;
    if (!(major_type_ == cbor::cbor_major_type::array && value_ == 2))
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const auto tags = reverse_tags();
    if (tags.empty())
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const uint64_t tag = tags.front();
    if (tag != 5)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }

    std::int64_t exponent{};
    cbor_item mantissa{};

    std::size_t index = 0;
    for (auto child : children())
    {
        if (index == 0)
        {
            auto r = child.get_int64();
            if (!r)
            {
                return result_type(jsoncons::unexpect, r.error());
            }
            exponent = *r;
        }
        if (index == 1)
        {
            if (child.major_type() == cbor_major_type::byte_string)
            {
                const auto child_tags = child.reverse_tags();
                if (child_tags.empty())
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, child.content_);
                }
                const uint64_t child_tag = child_tags.front();
                if (!(child_tag == 2 || child_tag == 3))
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
                }
            }
            else if (!child.is_integer())
            {
                return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
            }
            mantissa = child;
        }
        ++index;
    }

    return result_type{value_type{exponent, mantissa}};
}

access_result<cbor_item::bigfloat_full_exp> cbor_item::get_bigfloat_full_exp() const noexcept
{
    using value_type = cbor_item::bigfloat_full_exp;
    using result_type = access_result<value_type>;
    if (!(major_type_ == cbor::cbor_major_type::array && value_ == 2))
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const auto tags = reverse_tags();
    if (tags.empty())
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const uint64_t tag = tags.front();
    if (tag != 5)
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }

    full_integer exponent{};
    cbor_item mantissa{};

    std::size_t index = 0;
    for (auto child : children())
    {
        if (index == 0)
        {
            auto integer_result = child.get_full_integer();
            if (!integer_result)
            {
                return result_type(jsoncons::unexpect, integer_result.error());
            }
            exponent = *integer_result;
        }
        if (index == 1)
        {
            if (child.major_type() == cbor_major_type::byte_string)
            {
                const auto child_tags = child.reverse_tags();
                if (child_tags.empty())
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, child.content_);
                }
                const uint64_t child_tag = child_tags.front();
                if (!(child_tag == 2 || child_tag == 3))
                {
                    return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
                }
            }
            else if (!child.is_integer())
            {
                return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
            }
            mantissa = child;
        }
        ++index;
    }

    return result_type{value_type{exponent, mantissa}};
}

access_result<cbor_item::full_integer> cbor_item::get_full_integer() const noexcept
{
    using value_type = cbor_item::full_integer;
    using result_type = access_result<value_type>;
    if (major_type_ == cbor::cbor_major_type::unsigned_integer)
    {
        return result_type{value_type{false, value_}};
    }
    if (major_type_ == cbor::cbor_major_type::negative_integer)
    {
        return result_type{value_type{true, value_}};
    }
    return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
}

access_result<cbor_item::bignum> cbor_item::get_bignum() const noexcept
{
    using value_type = cbor_item::bignum;
    using result_type = access_result<value_type>;

    const auto tags = reverse_tags();
    if (tags.empty())
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const uint64_t tag = tags.front();
    if (!(tag == 2 || tag == 3))
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    if (major_type() != cbor_major_type::byte_string)
    {
        return result_type(jsoncons::unexpect, access_errc::invalid_cbor_tag_content, content_);
    }
    return result_type{value_type{(tag == 3), jsoncons::span<const uint8_t>{content_, value_}}};
}

access_result<cbor_item::multi_array> cbor_item::get_multi_array() const noexcept
{
    using value_type = cbor_item::multi_array;
    using result_type = access_result<value_type>;

    const auto tags = reverse_tags();
    if (tags.empty())
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    const uint64_t tag = tags.front();
    if (!(tag == 0x28 || tag == 0x0410))
    {
        return result_type(jsoncons::unexpect, access_errc::type_mismatch, content_);
    }
    if (major_type() != cbor_major_type::array)
    {
        return result_type(jsoncons::unexpect, access_errc::invalid_cbor_tag_content, content_);
    }

    value_type value;

    value.layout = tag == 0x28 ? array_layout::row_major : array_layout::column_major;

    auto child_view = children();
    auto it = child_view.begin();
    auto last = child_view.end();

    if (it != last)
    {
        value.shape = *it++;
        if (it != last)
        {
            value.elements = *it++;
            if (it == last)
            {
                return result_type{value};
            }
        }   
    }

    return result_type(jsoncons::unexpect, access_errc::invalid_cbor_tag_content, content_);
}

inline
expected<void, access_error > validate_utf8(const cbor_item& item) noexcept
{
    using result_type = expected<void, access_error >;
    if (item.major_type() != cbor_major_type::text_string)
    {
        return result_type{jsoncons::unexpect, access_errc::type_mismatch, item.content_};
    }

    if (item.indefinite())
    {
        for (const cbor_item chunk : item.children())
        {
            const char* s = reinterpret_cast<const char*>(chunk.content_);
            std::size_t length = static_cast<std::size_t>(chunk.value_);
            if (unicode_traits::validate(s, length).ec != unicode_traits::unicode_errc{})
            {
                return result_type{unexpect, access_errc::invalid_utf8, item.content_};
            }
        }
    }
    else
    {
        const char* s = reinterpret_cast<const char*>(item.content_);
        std::size_t length = static_cast<std::size_t>(item.value_);
        if (unicode_traits::validate(s, length).ec != unicode_traits::unicode_errc{})
        {
            return result_type{unexpect, access_errc::invalid_utf8, nullptr};
        }
    }

    return result_type{};
}

} // namespace ondemand
} // namespace cbor
} // namespace jsoncons

#endif // JSONCONS_EXT_CBOR_CBOR_ONDEMAND_HPP
