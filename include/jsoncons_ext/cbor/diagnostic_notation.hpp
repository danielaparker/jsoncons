// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
// Original contribution by ky438 via PR #754

// See https://github.com/danielaparker/jsoncons for latest versionskip_string_chunks

#ifndef JSONCONS_EXT_CBOR_CBOR_DIAGNOSTIC_NOTATION_HPP
#define JSONCONS_EXT_CBOR_CBOR_DIAGNOSTIC_NOTATION_HPP

#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <cassert>

namespace jsoncons {
namespace cbor {
namespace ondemand {

namespace detail {

enum class diagnostic_mode : uint8_t
{
    array,
    map,
    byte_string,
    text_string
};

using child_iterator = decltype(
    std::declval<const cbor_item&>().children().begin());

struct diagnostic_frame
{
    diagnostic_mode mode;
    child_iterator current;
    child_iterator end;
    std::size_t tag_count;
    bool first;
    bool is_key;
};

inline 
void append_quoted_string(jsoncons::string_view value, std::string& str)
{
    static constexpr char hex[] = "0123456789abcdef";

    str += '"';

    for (unsigned char ch : value)
    {
        switch (ch)
        {
            case '"':
                str += "\\\"";
                break;
            case '\\':
                str += "\\\\";
                break;
            case '\b':
                str += "\\b";
                break;
            case '\f':
                str += "\\f";
                break;
            case '\n':
                str += "\\n";
                break;
            case '\r':
                str += "\\r";
                break;
            case '\t':
                str += "\\t";
                break;
            default:
                if (ch < 0x20)
                {
                    str += "\\u00";
                    str += hex[ch >> 4];
                    str += hex[ch & 0x0f];
                }
                else
                {
                    str += static_cast<char>(ch);
                }
                break;
        }
    }

    str += '"';
}

inline 
void append_byte_string(jsoncons::span<const uint8_t> value, std::string& str)
{
    static constexpr char hex[] = "0123456789abcdef";

    str += "h'";

    for (uint8_t byte : value)
    {
        str += hex[byte >> 4];
        str += hex[byte & 0x0f];
    }

    str += '\'';
}

inline 
void append_floating_point(double value, uint8_t additional_info, 
    std::string& str)
{
    if (std::isnan(value))
    {
        str += "NaN";
    }
    else if (std::isinf(value))
    {
        str += std::signbit(value) ? "-Infinity" : "Infinity";
    }
    else
    {
        std::ostringstream os;
        os.imbue(std::locale::classic());
        os << std::setprecision(
            std::numeric_limits<double>::max_digits10)
           << value;

        auto s = os.str();

        // Distinguish floating-point values from integers.
        if (s.find_first_of(".eE") == std::string::npos)
        {
            s += ".0";
        }

        str += s;
    }

    switch (additional_info)
    {
        case 25:
            str += "_1";
            break;
        case 26:
            str += "_2";
            break;
        case 27:
            str += "_3";
            break;
    }
}

inline
void append_scalar_diagnostic_notation(
    const cbor_item& item, std::string& str)
{
    switch (item.major_type())
    {
        case cbor_major_type::unsigned_integer:
            str += std::to_string(item.argument());
            break;
        case cbor_major_type::negative_integer:
            str += '-';

            if (item.argument() ==
                (std::numeric_limits<uint64_t>::max)())
            {
                str += "18446744073709551616";
            }
            else
            {
                str += std::to_string(item.argument() + 1);
            }
            break;
        case cbor_major_type::byte_string:
        {
            assert(!item.indefinite());
            auto result = item.get_byte_string();
            assert(result); // By design, shouldn't happen
            append_byte_string(*result, str);
            break;
        }
        case cbor_major_type::text_string:
        {
            assert(!item.indefinite());
            auto result = item.get_string();
            assert(result); // By design, shouldn't happen
            append_quoted_string(*result, str);
            break;
        }
        case cbor_major_type::simple:
        {
                const auto ai = item.additional_info();
                if (ai >= 25 && ai <= 27)
                {
                    auto result = item.get_double();
                    assert (result);  // By design shouldn't happen

                    append_floating_point(*result, ai, str);
                }
                else
                {
                    switch (item.argument())
                    {
                        case 20:
                            str += "false";
                            break;
                        case 21:
                            str += "true";
                            break;
                        case 22:
                            str += "null";
                            break;
                        case 23:
                            str += "undefined";
                            break;
                        default:
                            str += "simple(";
                            str += std::to_string(item.argument());
                            str += ')';
                            break;
                    }
                }
                break;
        }
        case cbor_major_type::array:
        case cbor_major_type::map:
        case cbor_major_type::tag:
            assert(false); // Handled by the traversal code
            break;
    }
}

inline void begin_diagnostic_item(
    const cbor_item& item,
    std::string& str,
    std::vector<diagnostic_frame>& stack)
{
    std::size_t tag_count = 0;

    for (auto tag : item.tags())
    {
        str += std::to_string(tag);
        str += '(';
        ++tag_count;
    }

    diagnostic_mode mode;

    switch (item.major_type())
    {
        case cbor_major_type::array:
            str += item.indefinite() ? "[_ " : "[";
            mode = diagnostic_mode::array;
            break;

        case cbor_major_type::map:
            str += item.indefinite() ? "{_ " : "{";
            mode = diagnostic_mode::map;
            break;

        case cbor_major_type::byte_string:
            if (!item.indefinite())
            {
                append_scalar_diagnostic_notation(item, str);
                str.append(tag_count, ')');
                return;
            }
            mode = diagnostic_mode::byte_string;
            break;

        case cbor_major_type::text_string:
            if (!item.indefinite())
            {
                append_scalar_diagnostic_notation(item, str);
                str.append(tag_count, ')');
                return;
            }
            mode = diagnostic_mode::text_string;
            break;

        default:
            append_scalar_diagnostic_notation(item, str);
            str.append(tag_count, ')');
            return;
    }

    auto children = item.children();
    auto first = children.begin();
    auto last = children.end();

    // Handle indefinite-length strings containing no chunks.
    if (first == last)
    {
        if (mode == diagnostic_mode::byte_string)
        {
            str += "h''_";
            str.append(tag_count, ')');
            return;
        }

        if (mode == diagnostic_mode::text_string)
        {
            str += "\"\"_";
            str.append(tag_count, ')');
            return;
        }
    }

    if (mode == diagnostic_mode::byte_string ||
        mode == diagnostic_mode::text_string)
    {
        str += "(_ ";
    }

    stack.push_back(diagnostic_frame{
        mode,
        first,
        last,
        tag_count,
        true,
        true
    });
}

} // namespace detail

inline
std::string diagnostic_notation(const cbor_item& item)
{
    std::string str;
    std::vector<detail::diagnostic_frame> stack;

    detail::begin_diagnostic_item(item, str, stack);

    while (!stack.empty())
    {
        auto& frame = stack.back();

        if (frame.current == frame.end)
        {
            switch (frame.mode)
            {
                case detail::diagnostic_mode::array:
                    str += ']';
                    break;

                case detail::diagnostic_mode::map:
                    str += '}';
                    break;

                case detail::diagnostic_mode::byte_string:
                case detail::diagnostic_mode::text_string:
                    str += ')';
                    break;
            }

            str.append(frame.tag_count, ')');
            stack.pop_back();
            continue;
        }

        if (frame.mode == detail::diagnostic_mode::map)
        {
            if (frame.is_key)
            {
                if (!frame.first)
                {
                    str += ", ";
                }
            }
            else
            {
                str += ": ";
            }

            frame.is_key = !frame.is_key;
        }
        else if (!frame.first)
        {
            str += ", ";
        }

        frame.first = false;

        auto child = *frame.current;
        ++frame.current;

        detail::begin_diagnostic_item(child, str, stack);
    }

    return str;
}

} // namespace ondemand
} // namespace cbor
} // namespace jsoncons

#endif // JSONCONS_EXT_CBOR_CBOR_DIAGNOSTIC_NOTATION_HPP