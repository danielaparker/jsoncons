// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_UTILITY_NUMBER_READERS_HPP
#define JSONCONS_UTILITY_NUMBER_READERS_HPP

#include <cctype>
#include <cmath> // std::ldexp
#include <cstddef>
#include <cstdint>
#include <locale>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits> // std::enable_if
#include <vector>

#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/json_exception.hpp>
#include <jsoncons/utility/more_type_traits.hpp>

namespace jsoncons { 

#if defined(JSONCONS_HAS_NEWLOCALE)

class numeric_locale
{
public:
    using locale_type = locale_t;
private:
    locale_type locale_;
public:
    numeric_locale()
        : locale_(newlocale(LC_NUMERIC_MASK, "C", nullptr))
    {
    }

    ~numeric_locale()
    {
        if (locale_ != nullptr)
        {
            freelocale(locale_);
        }
    }

    numeric_locale(const numeric_locale&) = delete;
    numeric_locale& operator=(const numeric_locale&) = delete;

    locale_type get() const noexcept
    {
        return locale_;
    }
};

#elif defined(_MSC_VER)

class numeric_locale
{
public:
    using locale_type = _locale_t;
private:
    locale_type locale_;
public:
    numeric_locale()
        : locale_(_create_locale(LC_NUMERIC, "C"))
    {
    }

    ~numeric_locale()
    {
        if (locale_ != nullptr)
        {
            _free_locale(locale_);
        }
    }

    numeric_locale(const numeric_locale&) = delete;
    numeric_locale& operator=(const numeric_locale&) = delete;

    locale_type get() const noexcept
    {
        return locale_;
    }
};

#endif

// Follows yyjson https://github.com/ibireme/yyjson

// Digit: '0'.
JSONCONS_INLINE_CONSTEXPR uint8_t digit_type_zero       = 1 << 0;

// Digit: [1-9]. 
JSONCONS_INLINE_CONSTEXPR uint8_t digit_type_nonzero    = 1 << 1;

// Plus sign (positive): '+'. 
JSONCONS_INLINE_CONSTEXPR uint8_t digit_type_pos        = 1 << 2;

// Minus sign (negative): '-'. 
JSONCONS_INLINE_CONSTEXPR uint8_t digit_type_neg        = 1 << 3;

// Decimal point: '.' 
JSONCONS_INLINE_CONSTEXPR uint8_t digit_type_dot        = 1 << 4;

// Exponent sign: 'e, 'E'. 
JSONCONS_INLINE_CONSTEXPR uint8_t digit_type_exp        = 1 << 5;

// Digit type table 
JSONCONS_INLINE_CONSTEXPR uint8_t digi_table[256] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x04, 0x00, 0x08, 0x10, 0x00,
    0x01, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/** Match a character with specified type. */
constexpr bool is_type(uint8_t d, uint8_t type) {
    return (digi_table[d] & type) != 0;
}

// Match a sign: '+', '-' 
constexpr bool is_char_sign(char d) {
    return is_type(static_cast<uint8_t>(d), (uint8_t)(digit_type_pos | digit_type_neg));
}

// Match a none zero digit: [1-9] 
constexpr bool is_char_nonzero_digit(char d) {
    return is_type(static_cast<uint8_t>(d), (uint8_t)digit_type_nonzero);
}

// Match a digit: [0-9] 
constexpr bool is_char_digit(char d) {
    return is_type(static_cast<uint8_t>(d), (uint8_t)(digit_type_zero | digit_type_nonzero));
}

// Match an exponent sign: 'e', 'E'. 
constexpr bool is_char_exp(char d) {
    return is_type(static_cast<uint8_t>(d), (uint8_t)digit_type_exp);
}

// Match a floating point indicator: '.', 'e', 'E'. 
constexpr bool is_char_dot_or_exp(char d) {
    return is_type(static_cast<uint8_t>(d), (uint8_t)(digit_type_dot | digit_type_exp));
}

// Match a digit or floating point indicator: [0-9], '.', 'e', 'E'. 
constexpr bool is_char_float(char d) {
    return is_type(static_cast<uint8_t>(d), (uint8_t)(digit_type_zero | digit_type_nonzero |
                                       digit_type_dot | digit_type_exp));
}
constexpr bool is_char_sign(wchar_t d) {
    return d == '+' || d == '-';
}

// Match a none zero digit: [1-9] 
constexpr bool is_char_nonzero_digit(wchar_t d) {
    return d >= '1' && d <= '9';
}

// Match a digit: [0-9] 
constexpr bool is_char_digit(wchar_t d) {
    return d >= '0' && d <= '9';
}

// Match an exponent sign: 'e', 'E'. 
constexpr bool is_char_exp(wchar_t d) {
    return d == 'e' || d == 'E';
}

// Match a floating point indicator: '.', 'e', 'E'. 
constexpr bool is_char_dot_or_exp(wchar_t d) {
    return d == '.' || d == 'e' || d == 'E';
}

// Match a digit or floating point indicator: [0-9], '.', 'e', 'E'. 
constexpr bool is_char_float(wchar_t d) {
    return is_char_digit(d) || is_char_dot_or_exp(d);
}

JSONCONS_INLINE_CONSTEXPR std::array<uint64_t,20> uint64_pow10_table = {
    1,                     // 0 / 10^0
    10,                    // 1 / 10^1
    100,                   // 2 / 10^2
    1000,                  // 3 / 10^3
    10000,                 // 4 / 10^4
    100000,                // 5 / 10^5
    1000000,               // 6 / 10^6
    10000000,              // 7 / 10^7
    100000000,             // 8 / 10^8
    1000000000,            // 9 / 10^9
    10000000000UL,          // 10 / 10^10
    100000000000UL,         // 11 / 10^11
    1000000000000UL,        // 12 / 10^12
    10000000000000UL,       // 13 / 10^13
    100000000000000UL,      // 14 / 10^14
    1000000000000000UL,     // 15 / 10^15
    10000000000000000UL,    // 16 / 10^16
    100000000000000000UL,   // 17 / 10^17
    1000000000000000000UL,   // 18 / 10^18
    10000000000000000000UL   // 19 / 10^19
};

template <typename CharT>
struct to_number_result
{
    const CharT* ptr;
    std::errc ec;
    constexpr to_number_result(const CharT* ptr_)
        : ptr(ptr_), ec(std::errc{})
    {
    }
    constexpr to_number_result(const CharT* ptr_, std::errc ec_)
        : ptr(ptr_), ec(ec_)
    {
    }

    to_number_result(const to_number_result&) = default;

    to_number_result& operator=(const to_number_result&) = default;

    constexpr explicit operator bool() const noexcept
    {
        return ec == std::errc{};
    }
    std::error_code error_code() const
    {
        return make_error_code(ec);
    }
};

enum class integer_chars_format : uint8_t {decimal=1,hex};
enum class integer_chars_state {initial,minus,integer,binary,octal,decimal,base16};

template <typename CharT>
bool is_base10(const CharT* s, std::size_t length)
{
    integer_chars_state state = integer_chars_state::initial;

    const CharT* end = s + length; 
    for (;s < end; ++s)
    {
        switch(state)
        {
            case integer_chars_state::initial:
            {
                switch(*s)
                {
                    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                        state = integer_chars_state::decimal;
                        break;
                    case '-':
                        state = integer_chars_state::minus;
                        break;
                    default:
                        return false;
                }
                break;
            }
            case integer_chars_state::minus:
            {
                switch(*s)
                {
                    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                        state = integer_chars_state::decimal;
                        break;
                    default:
                        return false;
                }
                break;
            }
            case integer_chars_state::decimal:
            {
                switch(*s)
                {
                    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                        break;
                    default:
                        return false;
                }
                break;
            }
            default:
                break;
        }
    }
    return state == integer_chars_state::decimal ? true : false;
}

template <typename T,typename CharT>
bool is_base16(const CharT* s, std::size_t length)
{
    integer_chars_state state = integer_chars_state::initial;

    const CharT* end = s + length; 
    for (;s < end; ++s)
    {
        switch(state)
        {
            case integer_chars_state::initial:
            {
                switch(*s)
                {
                    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9': // Must be base16
                    case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                    case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                        state = integer_chars_state::base16;
                        break;
                    default:
                        return false;
                }
                break;
            }
            case integer_chars_state::base16:
            {
                switch(*s)
                {
                    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9': // Must be base16
                    case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                    case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                        state = integer_chars_state::base16;
                        break;
                    default:
                        return false;
                }
                break;
            }
            default:
                break;
        }
    }
    return state == integer_chars_state::base16 ? true : false;
}
    
template <typename T,typename CharT>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized && !ext_traits::integer_limits<T>::is_signed,to_number_result<CharT>>::type
dec_to_integer(const CharT* s, std::size_t length, T& value)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<CharT>(s, std::errc::invalid_argument);
    }

    static constexpr T max_value = (ext_traits::integer_limits<T>::max)();
    static constexpr T max_value_div_10 = max_value / 10;

    T num = 0;
    const CharT* cur = s;
    const CharT* last = s + length;
    static constexpr std::size_t digits10 = static_cast<std::size_t>(ext_traits::integer_limits<T>::digits10);
    const std::size_t n = (std::min)(digits10, length);
    const CharT* stop = s + n;
     
    while (cur < stop)
    {
        uint8_t d;
        if (JSONCONS_LIKELY((d = static_cast<uint8_t>(*cur - '0')) <= 9) )
        {
            num = static_cast<T>(d) + num*10;
        }
        else
        {
            return to_number_result<CharT>(cur, std::errc::invalid_argument);
        }
        ++cur;
    }
    if (cur == last)
    {
        value = num;
        return to_number_result<CharT>(cur, std::errc{});
    }
    if (cur+1 != last)
    {
        return to_number_result<CharT>(cur, std::errc::result_out_of_range);
    }
    if (is_char_digit(*cur))
    {
        if (num > max_value_div_10)
        {
            return to_number_result<CharT>(cur, std::errc::result_out_of_range);
        }
        uint8_t d = static_cast<uint8_t>(*cur - '0');
        num = num*10;
        if (num > max_value - d)
        {
            return to_number_result<CharT>(s, std::errc::result_out_of_range);
        }
        num += d;
        ++cur;
        value = num;
        return to_number_result<CharT>(cur, std::errc{});
    }
    
    return to_number_result<CharT>(cur, std::errc::invalid_argument);
}

template <typename T,typename CharT>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized && ext_traits::integer_limits<T>::is_signed,to_number_result<CharT>>::type
dec_to_integer(const CharT* s, std::size_t length, T& value)
{
    if (length == 0)
    {
        return to_number_result<CharT>(s, std::errc::invalid_argument);
    }

    bool sign = *s == '-';
    s += sign;
    length -= sign;

    using U = typename ext_traits::make_unsigned<T>::type;

    U num;
    auto ru = dec_to_integer(s, length, num);
    if (ru.ec != std::errc{})
    {
        return to_number_result<CharT>(ru.ptr, ru.ec);
    }
    if (sign)
    {
        if (num > static_cast<U>(-((ext_traits::integer_limits<T>::lowest)()+T(1))) + U(1))
        {
            return to_number_result<CharT>(ru.ptr, std::errc::result_out_of_range);
        }
        else
        {
            value = static_cast<T>(U(0) - num);
            return to_number_result<CharT>(ru.ptr, std::errc{});
        }
    }
    else
    {
        if (num > static_cast<U>((ext_traits::integer_limits<T>::max)()))
        {
            return to_number_result<CharT>(ru.ptr, std::errc::result_out_of_range);
        }
        else
        {
            value = static_cast<T>(num);
            return to_number_result<CharT>(ru.ptr, std::errc{});
        }
    }
}

template <typename T,typename CharT>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized && !ext_traits::integer_limits<T>::is_signed,to_number_result<CharT>>::type
to_integer(const CharT* s, std::size_t length, T& n)
{
    n = 0;

    integer_chars_state state = integer_chars_state::initial;

    const CharT* end = s + length; 
    while (s < end)
    {
        switch(state)
        {
            case integer_chars_state::initial:
            {
                switch(*s)
                {
                    case '0':
                        state = integer_chars_state::integer; // Could be binary, octal, hex 
                        ++s;
                        break;
                    case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9': // Must be decimal
                        state = integer_chars_state::decimal;
                        break;
                    default:
                        return to_number_result<CharT>(s, std::errc::invalid_argument);
                }
                break;
            }
            case integer_chars_state::integer:
            {
                switch(*s)
                {
                    case 'b':case 'B':
                    {
                        state = integer_chars_state::binary;
                        ++s;
                        break;
                    }
                    case 'x':case 'X':
                    {
                        state = integer_chars_state::base16;
                        ++s;
                        break;
                    }
                    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                    {
                        state = integer_chars_state::octal;
                        break;
                    }
                    default:
                        return to_number_result<CharT>(s, std::errc::invalid_argument);
                }
                break;
            }
            case integer_chars_state::binary:
            {
                static constexpr T max_value = (ext_traits::integer_limits<T>::max)();
                static constexpr T max_value_div_2 = max_value / 2;
                for (; s < end; ++s)
                {
                    T x = 0;
                    switch(*s)
                    {
                        case '0':case '1':
                            x = static_cast<T>(*s) - static_cast<T>('0');
                            break;
                        default:
                            return to_number_result<CharT>(s, std::errc::invalid_argument);
                    }
                    if (n > max_value_div_2)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }
                    n = n * 2;
                    if (n > max_value - x)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }
                    n += x;
                }
                break;
            }
            case integer_chars_state::octal:
            {
                static constexpr T max_value = (ext_traits::integer_limits<T>::max)();
                static constexpr T max_value_div_8 = max_value / 8;
                for (; s < end; ++s)
                {
                    T x = 0;
                    switch(*s)
                    {
                        case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':
                            x = static_cast<T>(*s) - static_cast<T>('0');
                            break;
                        default:
                            return to_number_result<CharT>(s, std::errc::invalid_argument);
                    }
                    if (n > max_value_div_8)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }
                    n = n * 8;
                    if (n > max_value - x)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }
                    n += x;
                }
                break;
            }
            case integer_chars_state::decimal:
            {
                static constexpr T max_value = (ext_traits::integer_limits<T>::max)();
                static constexpr T max_value_div_10 = max_value / 10;
                for (; s < end; ++s)
                {
                    T x = 0;
                    switch(*s)
                    {
                        case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                            x = static_cast<T>(*s) - static_cast<T>('0');
                            break;
                        default:
                            return to_number_result<CharT>(s, std::errc::invalid_argument);
                    }
                    if (n > max_value_div_10)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }
                    n = n * 10;
                    if (n > max_value - x)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }
                    n += x;
                }
                break;
            }
            case integer_chars_state::base16:
            {
                static constexpr T max_value = (ext_traits::integer_limits<T>::max)();
                static constexpr T max_value_div_16 = max_value / 16;
                for (; s < end; ++s)
                {
                    CharT c = *s;
                    T x = 0;
                    switch (c)
                    {
                        case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                            x = static_cast<T>(c - '0');
                            break;
                        case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                            x = static_cast<T>(c - ('a' - 10));
                            break;
                        case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                            x = static_cast<T>(c - ('A' - 10));
                            break;
                        default:
                            return to_number_result<CharT>(s, std::errc::invalid_argument);
                    }
                    if (n > max_value_div_16)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }
                    n = n * 16;
                    if (n > max_value - x)
                    {
                        return to_number_result<CharT>(s, std::errc::result_out_of_range);
                    }

                    n += x;
                }
                break;
            }
            default:
                JSONCONS_UNREACHABLE();
                break;
        }
    }
    return (state == integer_chars_state::initial) ? to_number_result<CharT>(s, std::errc::invalid_argument) : to_number_result<CharT>(s, std::errc{});
}

template <typename T,typename CharT>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized && ext_traits::integer_limits<T>::is_signed,to_number_result<CharT>>::type
to_integer(const CharT* s, std::size_t length, T& n)
{
    n = 0;

    if (length == 0)
    {
        return to_number_result<CharT>(s, std::errc::invalid_argument);
    }

    bool is_negative = *s == '-' ? true : false;
    if (is_negative)
    {
        ++s;
        --length;
    }

    using U = typename ext_traits::make_unsigned<T>::type;

    U u;
    auto ru = to_integer(s, length, u);
    if (ru.ec != std::errc{})
    {
        return to_number_result<CharT>(ru.ptr, ru.ec);
    }
    if (is_negative)
    {
        if (u > static_cast<U>(-((ext_traits::integer_limits<T>::lowest)()+T(1))) + U(1))
        {
            return to_number_result<CharT>(ru.ptr, std::errc::result_out_of_range);
        }
        else
        {
            n = static_cast<T>(U(0) - u);
            return to_number_result<CharT>(ru.ptr, std::errc{});
        }
    }
    else
    {
        if (u > static_cast<U>((ext_traits::integer_limits<T>::max)()))
        {
            return to_number_result<CharT>(ru.ptr, std::errc::result_out_of_range);
        }
        else
        {
            n = static_cast<T>(u);
            return to_number_result<CharT>(ru.ptr, std::errc{});
        }
    }
}

template <typename T,typename CharT>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized,to_number_result<CharT>>::type
to_integer(const CharT* s, T& n)
{
    return to_integer<T,CharT>(s, std::char_traits<CharT>::length(s), n);
}

// double_to_integer

// Converts val to an integer, truncating toward zero, and returns false if
// the result is not representable in T. A static_cast is undefined in that
// case (C++ [conv.fpint]), including when val is NaN.

template <typename T>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized,bool>::type
double_to_integer(double val, T& n)
{
    // Both bounds are powers of two, so they are exact in a double. They are
    // computed from the number of value bits rather than from the limits
    // themselves, which need not be convertible to a double.
    const double upper = std::ldexp(1.0, ext_traits::integer_limits<T>::digits);
    const double lower = ext_traits::integer_limits<T>::is_signed ? -upper : 0.0;

    if (!(val >= lower && val < upper))
    {
        return false;
    }
    n = static_cast<T>(val);
    return true;
}

// hex_to_integer

template <typename T,typename CharT>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized && ext_traits::integer_limits<T>::is_signed,to_number_result<CharT>>::type
hex_to_integer(const CharT* s, std::size_t length, T& n)
{
    static_assert(ext_traits::integer_limits<T>::is_specialized, "Integer type not specialized");
    JSONCONS_ASSERT(length > 0);

    n = 0;

    const CharT* end = s + length; 
    if (*s == '-')
    {
        static constexpr T min_value = (ext_traits::integer_limits<T>::lowest)();
        static constexpr T min_value_div_16 = min_value / 16;
        ++s;
        for (; s < end; ++s)
        {
            CharT c = *s;
            T x = 0;
            switch (c)
            {
                case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                    x = c - '0';
                    break;
                case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                    x = c - ('a' - 10);
                    break;
                case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                    x = c - ('A' - 10);
                    break;
                default:
                    return to_number_result<CharT>(s, std::errc::invalid_argument);
            }
            if (n < min_value_div_16)
            {
                return to_number_result<CharT>(s, std::errc::result_out_of_range);
            }
            n = n * 16;
            if (n < min_value + x)
            {
                return to_number_result<CharT>(s, std::errc::result_out_of_range);
            }
            n -= x;
        }
    }
    else
    {
        static constexpr T max_value = (ext_traits::integer_limits<T>::max)();
        static constexpr T max_value_div_16 = max_value / 16;
        for (; s < end; ++s)
        {
            CharT c = *s;
            T x = 0;
            switch (c)
            {
                case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                    x = c - '0';
                    break;
                case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                    x = c - ('a' - 10);
                    break;
                case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                    x = c - ('A' - 10);
                    break;
                default:
                    return to_number_result<CharT>(s, std::errc::invalid_argument);
            }
            if (n > max_value_div_16)
            {
                return to_number_result<CharT>(s, std::errc::result_out_of_range);
            }
            n = n * 16;
            if (n > max_value - x)
            {
                return to_number_result<CharT>(s, std::errc::result_out_of_range);
            }

            n += x;
        }
    }

    return to_number_result<CharT>(s, std::errc{});
}

template <typename T,typename CharT>
typename std::enable_if<ext_traits::integer_limits<T>::is_specialized && !ext_traits::integer_limits<T>::is_signed,to_number_result<CharT>>::type
hex_to_integer(const CharT* s, std::size_t length, T& n)
{
    static_assert(ext_traits::integer_limits<T>::is_specialized, "Integer type not specialized");
    JSONCONS_ASSERT(length > 0);

    n = 0;
    const CharT* end = s + length; 

    static constexpr T max_value = (ext_traits::integer_limits<T>::max)();
    static constexpr T max_value_div_16 = max_value / 16;
    for (; s < end; ++s)
    {
        CharT c = *s;
        T x = *s;
        switch (c)
        {
            case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8': case '9':
                x = c - '0';
                break;
            case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':
                x = c - ('a' - 10);
                break;
            case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':
                x = c - ('A' - 10);
                break;
            default:
                return to_number_result<CharT>(s, std::errc::invalid_argument);
        }
        if (n > max_value_div_16)
        {
            return to_number_result<CharT>(s, std::errc::result_out_of_range);
        }
        n = n * 16;
        if (n > max_value - x)
        {
            return to_number_result<CharT>(s, std::errc::result_out_of_range);
        }

        n += x;
    }

    return to_number_result<CharT>(s, std::errc{});
}

namespace detail {

    inline double strtod_nt(const char* s, char** endptr)
    {
        return strtod(s, endptr);
    }

    inline double strtod_nt(const wchar_t* s, wchar_t** endptr)
    {
        return wcstod(s, endptr);
    }

    // strtod and wcstod take a null terminated string, so [s, s+length) is copied
    // before it is passed to them, otherwise they read past the end of the range
    // and a character that follows it becomes part of the number. Returns the
    // number of characters consumed.
    template <typename CharT>
    std::size_t strtod_range(const CharT* s, std::size_t length, double& val)
    {
        std::basic_string<CharT> buf(s, length);
        CharT* endptr = nullptr;
        val = strtod_nt(buf.c_str(), &endptr);
        std::size_t n = static_cast<std::size_t>(endptr - buf.c_str());
        if (n < length && buf[n] == static_cast<CharT>('.'))
        {
            // The decimal point of the current locale is not '.'
            buf[n] = static_cast<CharT>(',');
            endptr = nullptr;
            val = strtod_nt(buf.c_str(), &endptr);
            n = static_cast<std::size_t>(endptr - buf.c_str());
        }
        return n;
    }

    // s is already null terminated, so it is handed to strtod or wcstod as is.
    // Only the retry for a locale whose decimal point is not '.' needs a copy,
    // because that one has to rewrite a character. Returns the number of
    // characters consumed.
    template <typename CharT>
    std::size_t strtod_nt_range(const CharT* s, std::size_t length, double& val)
    {
        CharT* endptr = nullptr;
        val = strtod_nt(s, &endptr);
        std::size_t n = static_cast<std::size_t>(endptr - s);
        if (n < length && s[n] == static_cast<CharT>('.'))
        {
            // The decimal point of the current locale is not '.'
            std::basic_string<CharT> buf(s, length);
            buf[n] = static_cast<CharT>(',');
            endptr = nullptr;
            val = strtod_nt(buf.c_str(), &endptr);
            n = static_cast<std::size_t>(endptr - buf.c_str());
        }
        return n;
    }

} // namespace detail

// decstr_to_double reads the range [s, s+length) and does not require s to be
// null terminated. decstr_to_double_unsafe is the same conversion for a caller
// that already has a null terminated string, and avoids the copy that the
// strtod family otherwise needs; its invariant is that s is null terminated and
// that length is the length of that string.

#if defined(JSONCONS_HAS_STD_FROM_CHARS) && JSONCONS_HAS_STD_FROM_CHARS

inline to_number_result<char> decstr_to_double(const char* s, std::size_t length, double& val) 
{
    const char* last = s+length;
    const auto res = std::from_chars(s, last, val);
    if (JSONCONS_LIKELY(res.ec == std::errc()))
    {
        return to_number_result<char>{res.ptr,res.ec};
    }
    if (JSONCONS_UNLIKELY(res.ptr != last))
    {
        return to_number_result<char>{res.ptr,std::errc::invalid_argument};
    }
    if (res.ec == std::errc::result_out_of_range)
    {
        bool negative = (s < last && *s == '-') ? true : false;
        val = negative ? -HUGE_VAL : HUGE_VAL;
    }

    return to_number_result<char>{res.ptr,res.ec};
}

inline to_number_result<wchar_t> decstr_to_double(const wchar_t* s, std::size_t length, double& val)
{
    std::string buf(length,'0');
    for (size_t i = 0; i < length; ++i)
    {
        buf[i] = static_cast<char>(s[i]);
    }
    
    const auto res = std::from_chars(buf.data(), buf.data()+length, val);
    if (JSONCONS_UNLIKELY(res.ptr != (buf.data()+length)))
    {
        return to_number_result<wchar_t>{s+(res.ptr-buf.data()),std::errc::invalid_argument};
    }
    return to_number_result<wchar_t>{s+length,res.ec};
}

// std::from_chars is already bounded, so there is nothing to save here

inline to_number_result<char> decstr_to_double_unsafe(const char* s, std::size_t length, double& val)
{
    return decstr_to_double(s, length, val);
}

inline to_number_result<wchar_t> decstr_to_double_unsafe(const wchar_t* s, std::size_t length, double& val)
{
    return decstr_to_double(s, length, val);
}

#elif defined(JSONCONS_HAS_MSC_STRTOD_L)

inline to_number_result<char> decstr_to_double(const char* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<char>{s, std::errc::invalid_argument};
    }
    // _strtod_l takes a null terminated string, so [s, s+length) is copied
    const std::string buf(s, length);
    char* endptr = nullptr;
    val = _strtod_l(buf.c_str(), &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - buf.c_str());
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<char>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<char>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<char>{s+length};
}

inline to_number_result<wchar_t> decstr_to_double(const wchar_t* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<wchar_t>{s, std::errc::invalid_argument};
    }
    // _wcstod_l takes a null terminated string, so [s, s+length) is copied
    const std::wstring buf(s, length);
    wchar_t* endptr = nullptr;
    val = _wcstod_l(buf.c_str(), &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - buf.c_str());
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<wchar_t>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<wchar_t>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<wchar_t>{s+length};
}

// s must be null terminated, and length must be its length

inline to_number_result<char> decstr_to_double_unsafe(const char* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<char>{s, std::errc::invalid_argument};
    }
    char* endptr = nullptr;
    val = _strtod_l(s, &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - s);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<char>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<char>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<char>{s+length};
}

inline to_number_result<wchar_t> decstr_to_double_unsafe(const wchar_t* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<wchar_t>{s, std::errc::invalid_argument};
    }
    wchar_t* endptr = nullptr;
    val = _wcstod_l(s, &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - s);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<wchar_t>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<wchar_t>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<wchar_t>{s+length};
}

#elif defined(JSONCONS_HAS_STRTOLD_L)

inline to_number_result<char> decstr_to_double(const char* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<char>{s, std::errc::invalid_argument};
    }
    // strtod_l takes a null terminated string, so [s, s+length) is copied
    const std::string buf(s, length);
    char* endptr = nullptr;
    val = strtod_l(buf.c_str(), &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - buf.c_str());
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<char>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<char>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<char>{s+length};
}

inline to_number_result<wchar_t> decstr_to_double(const wchar_t* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<wchar_t>{s, std::errc::invalid_argument};
    }
    // wcstod_l takes a null terminated string, so [s, s+length) is copied
    const std::wstring buf(s, length);
    wchar_t* endptr = nullptr;
    val = wcstod_l(buf.c_str(), &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - buf.c_str());
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<wchar_t>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<wchar_t>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<wchar_t>{s+length};
}

// s must be null terminated, and length must be its length

inline to_number_result<char> decstr_to_double_unsafe(const char* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<char>{s, std::errc::invalid_argument};
    }
    char* endptr = nullptr;
    val = strtod_l(s, &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - s);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<char>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<char>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<char>{s+length};
}

inline to_number_result<wchar_t> decstr_to_double_unsafe(const wchar_t* s, std::size_t length, double& val)
{
    static const numeric_locale locale;

    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<wchar_t>{s, std::errc::invalid_argument};
    }
    wchar_t* endptr = nullptr;
    val = wcstod_l(s, &endptr, locale.get());
    const std::size_t n = static_cast<std::size_t>(endptr - s);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<wchar_t>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<wchar_t>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<wchar_t>{s+length};
}

#else

inline to_number_result<char> decstr_to_double(const char* s, std::size_t length, double& val)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<char>{s, std::errc::invalid_argument};
    }
    const std::size_t n = detail::strtod_range(s, length, val);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<char>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<char>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<char>{s+length};
}

inline to_number_result<wchar_t> decstr_to_double(const wchar_t* s, std::size_t length, double& val)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<wchar_t>{s, std::errc::invalid_argument};
    }
    const std::size_t n = detail::strtod_range(s, length, val);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<wchar_t>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<wchar_t>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<wchar_t>{s+length};
}

// s must be null terminated, and length must be its length

inline to_number_result<char> decstr_to_double_unsafe(const char* s, std::size_t length, double& val)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<char>{s, std::errc::invalid_argument};
    }
    const std::size_t n = detail::strtod_nt_range(s, length, val);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<char>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<char>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<char>{s+length};
}

inline to_number_result<wchar_t> decstr_to_double_unsafe(const wchar_t* s, std::size_t length, double& val)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<wchar_t>{s, std::errc::invalid_argument};
    }
    const std::size_t n = detail::strtod_nt_range(s, length, val);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<wchar_t>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<wchar_t>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<wchar_t>{s+length};
}

inline to_number_result<char> decstr_to_double(char* s, std::size_t length)
{
    double val{0};
    return decstr_to_double(static_cast<const char*>(s), length, val);
}

inline to_number_result<wchar_t> decstr_to_double(wchar_t* s, std::size_t length)
{
    double val{0};
    return decstr_to_double(static_cast<const wchar_t*>(s), length, val);
}

#endif

// s must be null terminated, and length must be its length

inline to_number_result<char> hexstr_to_double_unsafe(const char* s, std::size_t length, double& val)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<char>{s, std::errc::invalid_argument};
    }
    const std::size_t n = detail::strtod_nt_range(s, length, val);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<char>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<char>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<char>{s+length};
}

inline to_number_result<wchar_t> hexstr_to_double_unsafe(const wchar_t* s, std::size_t length, double& val)
{
    if (JSONCONS_UNLIKELY(length == 0))
    {
        return to_number_result<wchar_t>{s, std::errc::invalid_argument};
    }
    const std::size_t n = detail::strtod_nt_range(s, length, val);
    if (JSONCONS_UNLIKELY(n != length))
    {
        return to_number_result<wchar_t>{s+n, std::errc::invalid_argument};
    }
    if (JSONCONS_UNLIKELY(val <= -HUGE_VAL || val >= HUGE_VAL))
    {
        return to_number_result<wchar_t>{s+length, std::errc::result_out_of_range};
    }
    return to_number_result<wchar_t>{s+length};
}
        
} // namespace jsoncons

#endif // JSONCONS_UTILITY_NUMBER_READERS_HPP
