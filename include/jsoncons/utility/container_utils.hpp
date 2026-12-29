// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_UTILITY_CONTAINER_UTILS_HPP
#define JSONCONS_UTILITY_CONTAINER_UTILS_HPP

#include <jsoncons/nonstd/compiler_support.hpp>
#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/utility/more_type_traits.hpp>

#include <string> // std::string
#include <limits>

namespace jsoncons { 

// length_fits

// Unsigned length, all values representable
template <typename SizeType, typename LengthType,
    typename std::enable_if<
        std::is_integral<SizeType>::value &&
        std::is_unsigned<SizeType>::value &&
        std::is_integral<LengthType>::value &&
        std::is_unsigned<LengthType>::value &&
        (std::numeric_limits<SizeType>::digits >=
         std::numeric_limits<LengthType>::digits), int>::type = 0>
constexpr bool length_fits(LengthType) noexcept
{
    return true;
}

// Signed length, all nonnegative values representable
template <typename SizeType, typename LengthType,
    typename std::enable_if<
        std::is_integral<SizeType>::value &&
        std::is_unsigned<SizeType>::value &&
        std::is_integral<LengthType>::value &&
        std::is_signed<LengthType>::value &&
        (std::numeric_limits<SizeType>::digits >=
         std::numeric_limits<LengthType>::digits), int>::type = 0>
constexpr bool length_fits(LengthType length) noexcept
{
    return length >= 0;
}

// Length type has a greater positive range
template <typename SizeType, typename LengthType,
    typename std::enable_if<
        std::is_integral<SizeType>::value &&
        std::is_unsigned<SizeType>::value &&
        std::is_integral<LengthType>::value &&
        (std::numeric_limits<SizeType>::digits <
         std::numeric_limits<LengthType>::digits), int>::type = 0>
constexpr bool length_fits(LengthType length) noexcept
{
    return length >= 0 &&
           length <= static_cast<LengthType>(
               (std::numeric_limits<SizeType>::max)());
}

// reserve_if_supported

template <typename Container,
    typename std::enable_if<
        !ext_traits::has_reserve<Container>::value, int>::type = 0>
void reserve_if_supported(Container&,
                          typename Container::size_type) noexcept
{
}

template <typename Container,
    typename std::enable_if<
        ext_traits::has_reserve<Container>::value, int>::type = 0>
void reserve_if_supported(Container& container,
                          typename Container::size_type length)
    noexcept(noexcept(container.reserve(length)))
{
    container.reserve(length);
}

} // namespace jsoncons

#endif // JSONCONS_UTILITY_CONTAINER_UTILS_HPP
