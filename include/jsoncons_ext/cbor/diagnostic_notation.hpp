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

namespace jsoncons {
namespace cbor {
namespace ondemand {

namespace detail {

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
access_result<void> append_diagnostic_notation(const cbor_item& item,
    std::string& str)
{
    // Opening tags, outermost first.
    std::size_t tag_count = 0;

    for (auto tag : item.tags())
    {
        str += std::to_string(tag);
        str += '(';
        ++tag_count;
    }

    switch (item.major_type())
    {
        case cbor_major_type::unsigned_integer:
        {
            str += std::to_string(item.argument());
            break;
        }
        case cbor_major_type::negative_integer:
        {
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
        }
        case cbor_major_type::byte_string:
        case cbor_major_type::text_string:
        {
            if (item.indefinite())
            {
                str += "(_ ";

                bool first = true;
                for (const auto child : item.children())
                {
                    if (!first)
                    {
                        str += ", ";
                    }

                    auto result =
                        append_diagnostic_notation(child, str);
                    if (!result)
                    {
                        return result;
                    }

                    first = false;
                }

                // Distinguish empty indefinite-length byte
                // strings from empty indefinite-length text strings.
                if (first)
                {
                    str += item.major_type() ==
                           cbor_major_type::byte_string
                         ? "h''" : "\"\"";
                }

                str += ')';
            }
            else if (item.major_type() ==
                     cbor_major_type::byte_string)
            {
                auto result = item.get_byte_string();
                if (!result)
                {
                    return access_result<void>(jsoncons::unexpect, result.error());
                }

                append_byte_string(*result, str);
            }
            else
            {
                auto result = item.get_string();
                if (!result)
                {
                    return access_result<void>(jsoncons::unexpect, result.error());
                }

                append_quoted_string(*result, str);
            }
            break;
        }
        case cbor_major_type::array:
        {
            str += '[';

            if (item.indefinite())
            {
                str += "_ ";
            }

            bool first = true;
            for (const auto child : item.children())
            {
                if (!first)
                {
                    str += ", ";
                }

                auto result =
                    append_diagnostic_notation(child, str);
                if (!result)
                {
                    return result;
                }

                first = false;
            }

            str += ']';
            break;
        }
        case cbor_major_type::map:
        {
            str += '{';

            if (item.indefinite())
            {
                str += "_ ";
            }

            bool first = true;
            for (const auto entry : item.as_map())
            {
                if (!first)
                {
                    str += ", ";
                }

                auto key_result =
                    append_diagnostic_notation(entry.first, str);
                if (!key_result)
                {
                    return key_result;
                }

                str += ": ";

                auto value_result =
                    append_diagnostic_notation(entry.second, str);
                if (!value_result)
                {
                    return value_result;
                }

                first = false;
            }

            str += '}';
            break;
        }
        case cbor_major_type::simple:
        {
            if (item.additional_info() >= 25 &&
                item.additional_info() <= 27)
            {
                auto result = item.get_double();
                if (!result)
                {
                    return access_result<void>(jsoncons::unexpect, result.error());
                }

                append_floating_point(
                    *result, item.additional_info(), str);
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
        case cbor_major_type::tag:
        {
            // Leading tags have already been processed.
            assert(false);
            break;
        }
    }

    // Closing tags.
    str.append(tag_count, ')');

    return {};
}

} // namespace detail

inline
access_result<std::string> diagnostic_notation(const cbor_item& item)
{
    std::string buf;
    auto result = detail::append_diagnostic_notation(item, buf);
    if (!result)
    {
        return access_result<std::string>{jsoncons::unexpect, result.error()};
    }
    return access_result<std::string>(std::move(buf));
}

} // namespace ondemand
} // namespace cbor
} // namespace jsoncons

#endif // JSONCONS_EXT_CBOR_CBOR_DIAGNOSTIC_NOTATION_HPP