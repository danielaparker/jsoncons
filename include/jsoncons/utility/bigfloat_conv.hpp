// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_UTILITY_BIGFLOAT_CONV_HPP
#define JSONCONS_UTILITY_BIGFLOAT_CONV_HPP

#include <bitset> // std::bitset
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <system_error>
#include <utility> // std::move
#include <vector>

#include <jsoncons/config/jsoncons_config.hpp>
#include <jsoncons/generic_visitor.hpp>
#include <jsoncons/json_type.hpp>
#include <jsoncons/typed_array.hpp>
#include <jsoncons/json_visitor.hpp>
#include <jsoncons/semantic_tag.hpp>
#include <jsoncons/ser_common.hpp>
#include <jsoncons/source.hpp>
#include <jsoncons/utility/binary.hpp>
#include <jsoncons/utility/bignum_error.hpp>
#include <jsoncons/utility/bigdec.hpp>
#include <jsoncons/utility/unicode_traits.hpp>

namespace jsoncons {

template <typename Allocator>
struct binary_interval {
    basic_bigint<Allocator> lo;
    basic_bigint<Allocator> hi;
    int128 exponent = 0;
};

// Compare a * 2^ae against b * 2^be.
// a and b must be nonnegative.
//
// The large exponent is never expanded into a basic_bigint<Allocator>.

template <typename Allocator>
jsoncons::expected<int, bignum_errc> compare_scaled(
    const basic_bigint<Allocator>& a, int128 ae,
    const basic_bigint<Allocator>& b, int128 be)
{
    using result_type = jsoncons::expected<int, bignum_errc>;

    const int128 alen =
        static_cast<int128>(a.bit_length());
    const int128 blen =
        static_cast<int128>(b.bit_length());

    if (alen == 0 || blen == 0) {
        if (alen == blen) return 0;
        return alen == 0 ? -1 : 1;
    }

    const int128 atop = alen + ae;
    const int128 btop = blen + be;

    if (atop != btop)
        return atop < btop ? -1 : 1;

    // Equal effective bit lengths imply that the
    // required alignment shift is bounded by the
    // sizes of a and b, not by the huge exponent.
    if (ae > be) {
        const int128 delta = ae - be;

        if (delta > static_cast<int128>(UINT64_MAX))
        {
            return result_type(jsoncons::unexpect, bignum_errc::bigfloat_shift_too_large);
        }

        basic_bigint<Allocator> aligned = a;
        aligned <<= (static_cast<uint64_t>(delta));

        if (aligned < b) return -1;
        if (aligned > b) return 1;
        return 0;
    }

    if (be > ae) {
        const int128 delta = be - ae;

        if (delta > static_cast<int128>(UINT64_MAX))
        {
            return result_type(jsoncons::unexpect, bignum_errc::bigfloat_shift_too_large);
        }

        basic_bigint<Allocator> aligned = b;
        aligned <<= (static_cast<uint64_t>(delta));

        if (a < aligned) return -1;
        if (a > aligned) return 1;
        return 0;
    }

    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

template <typename Allocator>
bignum_errc normalize_interval(
    binary_interval<Allocator>& x,
    uint64_t workingBits)
{
    const uint128 n = x.hi.bit_length();

    if (n <= workingBits)
        return bignum_errc{};

    const uint128 amount =
        n - static_cast<uint128>(workingBits);

    if (amount > static_cast<uint128>(UINT64_MAX))
    {
        return bignum_errc::bigfloat_shift_too_large;
    }

    const uint64_t shift = static_cast<uint64_t>(amount);

    const bool upperDiscarded =
        x.hi.any_low_bits(shift);

    x.lo >>= (shift);
    x.hi >>= (shift);

    if (upperDiscarded)
        x.hi += basic_bigint<Allocator>(1);

    x.exponent += static_cast<int128>(shift);

    return bignum_errc{};
}

template <typename Allocator>
jsoncons::expected<binary_interval<Allocator>, bignum_errc> exact_interval(
    const basic_bigint<Allocator>& value,
    int128 exponent,
    uint64_t workingBits)
{
    using result_type = jsoncons::expected<binary_interval<Allocator>, bignum_errc>;

    binary_interval<Allocator> result{
        value, value, exponent
    };

    const auto ec = normalize_interval(result, workingBits);
    if (JSONCONS_UNLIKELY(ec != bignum_errc{}))
    {
        return result_type(jsoncons::unexpect, ec);
    }

    return result_type(std::move(result));
}

template <typename Allocator>
jsoncons::expected<binary_interval<Allocator>, bignum_errc> multiply_intervals(
    const binary_interval<Allocator>& a,
    const binary_interval<Allocator>& b,
    uint64_t workingBits)
{
    using result_type = jsoncons::expected<binary_interval<Allocator>, bignum_errc>;

    binary_interval<Allocator> result{
        a.lo * b.lo,
        a.hi * b.hi,
        a.exponent + b.exponent
    };

    const auto ec = normalize_interval(result, workingBits);
    if (JSONCONS_UNLIKELY(ec != bignum_errc{}))
    {
        return result_type(jsoncons::unexpect, ec);
    }

    return result_type(std::move(result));
}

// Bounded-size representation of 5^exponent.
template <typename Allocator>
jsoncons::expected<binary_interval<Allocator>, bignum_errc> pow5_interval(
    uint64_t exponent,
    uint64_t workingBits)
{
    auto result =
        exact_interval(basic_bigint<Allocator>(1), 0, workingBits);
    if (JSONCONS_UNLIKELY(!result))
    {
        return result;
    }

    auto base =
        exact_interval(basic_bigint<Allocator>(5), 0, workingBits);
    if (JSONCONS_UNLIKELY(!base))
    {
        return base;
    }

    while (exponent != 0) {
        if (exponent & 1) {
            result = multiply_intervals(
                *result, *base, workingBits
            );
            if (JSONCONS_UNLIKELY(!result))
            {
                return result;
            }
        }

        exponent >>= 1;

        if (exponent != 0) {
            base = multiply_intervals(
                *base, *base, workingBits
            );
            if (JSONCONS_UNLIKELY(!base))
            {
                return base;
            }
        }
    }

    return result;
}

// Test exact equality:
//
//     unscaled * 2^exponent == 10^k
//
// This is used only when interval comparison
// cannot distinguish the operands.
template <typename Allocator>
jsoncons::expected<bool, bignum_errc> exactly_power_of_ten(
    const basic_bigint<Allocator>& unscaled,
    uint64_t exponent,
    uint64_t k)
{
    using result_type = jsoncons::expected<bool, bignum_errc>;

    // 10^k = 5^k * 2^k.
    // An integer unscaled cannot compensate for
    // more powers of 2 on the left.
    if (exponent > k)
        return false;

    // 5^k has more than k bits for k > 0.
    // Avoid allocating an enormous power.
    if (static_cast<uint128>(k) >
        unscaled.bit_length())
        return false;

    const basic_bigint<Allocator> power5 =
        powb(basic_bigint<Allocator>(5), k);

    const auto cmp = compare_scaled(
        unscaled, static_cast<int128>(exponent),
        power5, static_cast<int128>(k));
    if (JSONCONS_UNLIKELY(!cmp))
    {
        return result_type(jsoncons::unexpect, cmp.error());
    }

    return *cmp == 0;
}

// Returns -1, 0, +1 for comparison with 10^k.
template <typename Allocator>
jsoncons::expected<int, bignum_errc> compare_power10(
    const basic_bigint<Allocator>& unscaled,
    uint64_t exponent,
    uint64_t k)
{
    using result_type = jsoncons::expected<int, bignum_errc>;

    uint64_t workingBits = 128;

    for (;;) {
        const auto value = exact_interval(
            unscaled,
            static_cast<int128>(exponent),
            workingBits
        );
        if (JSONCONS_UNLIKELY(!value))
        {
            return result_type(jsoncons::unexpect, value.error());
        }

        auto power =
            pow5_interval<Allocator>(k, workingBits);
        if (JSONCONS_UNLIKELY(!power))
        {
            return result_type(jsoncons::unexpect, power.error());
        }

        power->exponent += static_cast<int128>(k);

        // The entire value interval is below 10^k.
        const auto cmpUpper = compare_scaled(
            value->hi, value->exponent,
            power->lo, power->exponent);
        if (JSONCONS_UNLIKELY(!cmpUpper))
        {
            return result_type(jsoncons::unexpect, cmpUpper.error());
        }

        if (*cmpUpper < 0)
        {
            return -1;
        }

        // The entire value interval is above 10^k.
        const auto cmpLower = compare_scaled(
            value->lo, value->exponent,
            power->hi, power->exponent);
        if (JSONCONS_UNLIKELY(!cmpLower))
        {
            return result_type(jsoncons::unexpect, cmpLower.error());
        }

        if (*cmpLower > 0)
        {
            return 1;
        }

        // Handle exact equality without endless refinement.
        const auto exact =
            exactly_power_of_ten(unscaled, exponent, k);
        if (JSONCONS_UNLIKELY(!exact))
        {
            return result_type(jsoncons::unexpect, exact.error());
        }

        if (*exact)
        {
            return 0;
        }
        if (workingBits > UINT64_MAX / 2)
        {
            return result_type(jsoncons::unexpect, bignum_errc::bigfloat_precision_overflow);
        }

        workingBits *= 2;
    }
}

// Find floor(log10(unscaled * 2^exponent)).
//
// This uses O(log(exponent + bit_length)) comparisons,
// without constructing the expanded value.
template <typename Allocator>
jsoncons::expected<uint64_t, bignum_errc> decimal_order(
    const basic_bigint<Allocator>& unscaled,
    uint64_t exponent)
{
    using result_type = jsoncons::expected<uint64_t, bignum_errc>;

    const uint128 upper =
        unscaled.bit_width() +
        static_cast<uint128>(exponent);

    if (upper > static_cast<uint128>(UINT64_MAX))
    {
        return result_type(jsoncons::unexpect, bignum_errc::bigfloat_decimal_exponent_overflow);
    }

    uint64_t low = 0;
    uint64_t high = static_cast<uint64_t>(upper);

    // The input is a positive integer, so it is >= 10^0.
    while (low < high)
    {
        const uint64_t mid =
            low + (high - low) / 2 + 1;

        const auto cmp =
            compare_power10(unscaled, exponent, mid);

        if (JSONCONS_UNLIKELY(!cmp))
        {
            return result_type(jsoncons::unexpect, cmp.error());
        }

        if (*cmp >= 0)
        {
            low = mid;
        }
        else
        {
            high = mid - 1;
        }
    }

    return low;
}

// Round a nonnegative rational number to the nearest
// integer, ties to even.
template <typename Allocator>
basic_bigint<Allocator> divide_round_even(
    const basic_bigint<Allocator>& numerator,
    const basic_bigint<Allocator>& denominator)
{
    basic_bigint<Allocator> remainder;

    basic_bigint<Allocator> quotient;
    numerator.divide(denominator, quotient, remainder, true);

    remainder <<= (1);

    if (remainder > denominator ||
        (remainder == denominator &&
         quotient.test_bit(0))) {
        quotient += basic_bigint<Allocator>(1);
    }

    return quotient;
}

// Round:
//
//     (numerator / denominator) * 2^binaryShift
//
// All shifts are bounded by the working precision
// when the decimal order has been chosen correctly.
template <typename Allocator>
jsoncons::expected<basic_bigint<Allocator>, bignum_errc> round_scaled_ratio(
    basic_bigint<Allocator> numerator,
    basic_bigint<Allocator> denominator,
    int128 binaryShift)
{
    using result_type = jsoncons::expected<basic_bigint<Allocator>, bignum_errc>;

    if (binaryShift >= 0) {
        if (binaryShift > static_cast<int128>(UINT64_MAX))
        {
            return result_type(jsoncons::unexpect, bignum_errc::bigfloat_shift_too_large);
        }

        numerator <<= (
            static_cast<uint64_t>(binaryShift));
    } else {
        const int128 maxShift =
            static_cast<int128>(UINT64_MAX);

        if (binaryShift < -maxShift)
        {
            return result_type(jsoncons::unexpect, bignum_errc::bigfloat_shift_too_large);
        }

        const uint64_t amount =
            static_cast<uint64_t>(-binaryShift);

        denominator <<= amount;
    }

    return divide_round_even(numerator, denominator);
}

// Exact midpoint test:
//
// m * 2^e == (q + 1/2) * 10^d
//
// Equivalently:
//
// m * 2^(e+1) == (2*q+1) * 5^d * 2^d
template <typename Allocator>
jsoncons::expected<bool, bignum_errc> exactly_halfway(
    const basic_bigint<Allocator>& unscaled,
    uint64_t exponent,
    uint64_t d,
    const basic_bigint<Allocator>& lowerRounded)
{
    using result_type = jsoncons::expected<bool, bignum_errc>;

    // The right side has exactly d factors of 2.
    // If the left side has more, equality is impossible.
    if (static_cast<uint128>(exponent) + 1 >
        static_cast<uint128>(d))
        return false;

    // With exponent + 1 <= d, an exact tie requires
    // 5^d to divide the input unscaled.
    // Therefore d cannot exceed its bit length.
    if (static_cast<uint128>(d) >
        unscaled.bit_length())
        return false;

    basic_bigint<Allocator> odd = lowerRounded;
    odd <<= (1);
    odd += basic_bigint<Allocator>(1);

    const basic_bigint<Allocator> power5 =
        powb(basic_bigint<Allocator>(5), d);

    odd *= power5;

    const auto cmp = compare_scaled(
        unscaled,
        static_cast<int128>(exponent) + 1,
        odd,
        static_cast<int128>(d));

    if (JSONCONS_UNLIKELY(!cmp))
    {
        return result_type(jsoncons::unexpect, cmp.error());
    }

    return *cmp == 0;
}

// Round m * 2^e / 10^d to nearest integer.
//
// Increase working precision only when the bounds
// do not determine a unique answer.
template <typename Allocator>
jsoncons::expected<basic_bigint<Allocator>, bignum_errc> rounded_decimal_mantissa(
    const basic_bigint<Allocator>& unscaled,
    uint64_t exponent,
    uint64_t d,
    uint64_t precision)
{
    using result_type = jsoncons::expected<basic_bigint<Allocator>, bignum_errc>;

    if (precision > (UINT64_MAX - 128) / 4)
    {
        return result_type(jsoncons::unexpect, bignum_errc::bigfloat_precision_overflow);
    }

    uint64_t workingBits =
        std::max<uint64_t>(128, precision * 4 + 128);

    for (;;) {
        const auto value = exact_interval(
            unscaled,
            static_cast<int128>(exponent),
            workingBits
        );
        if (JSONCONS_UNLIKELY(!value))
        {
            return result_type(jsoncons::unexpect, value.error());
        }

        const auto power =
            pow5_interval<Allocator>(d, workingBits);
        if (JSONCONS_UNLIKELY(!power))
        {
            return result_type(jsoncons::unexpect, power.error());
        }

        const int128 shift =
            value->exponent -
            power->exponent -
            static_cast<int128>(d);

        auto lower = round_scaled_ratio(
            value->lo, power->hi, shift);

        if (JSONCONS_UNLIKELY(!lower))
        {
            return lower;
        }

        auto upper = round_scaled_ratio(
            value->hi, power->lo, shift);

        if (JSONCONS_UNLIKELY(!upper))
        {
            return upper;
        }

        if (*lower == *upper)
        {
            return lower;
        }
        // Exact ties can otherwise remain ambiguous forever.
        basic_bigint<Allocator> next = *lower;
        next += basic_bigint<Allocator>(1);

        if (*upper == next)
        {
            const auto halfway =
                exactly_halfway(unscaled, exponent, d, *lower);

            if (JSONCONS_UNLIKELY(!halfway))
            {
                return result_type(jsoncons::unexpect, halfway.error());
            }

            if (*halfway)
            {
                if (lower->test_bit(0))
                {
                    return upper;
                }
                return lower;
            }
        }

        if (workingBits > UINT64_MAX / 2)
        {
            return result_type(jsoncons::unexpect, bignum_errc::bigfloat_precision_overflow);
        }
        workingBits *= 2;
    }
}

// Compact an exact positive integer m * 2^e
// by moving as many powers of 10 as possible
// into a negative decimal scale.
template <typename Allocator>
jsoncons::expected<basic_bigdec<Allocator>, bignum_errc> compact_exact_positive(
    basic_bigint<Allocator> unscaled,
    uint64_t exponent)
{
    using result_type = jsoncons::expected<basic_bigdec<Allocator>, bignum_errc>;

    uint64_t canceled = 0;

    constexpr uint64_t maxNegativeScaleMagnitude =
        uint64_t(1) << 63;

    while (canceled < exponent &&
           unscaled.mod_small(5) == 0)
    {
        if (canceled == maxNegativeScaleMagnitude)
        {
            return result_type(jsoncons::unexpect, bignum_errc::bigfloat_decimal_scale_overflow);
        }

        unscaled.divmod_small(5);
        ++canceled;
    }

    unscaled <<= (exponent - canceled);

    const int64_t scale =
        canceled == maxNegativeScaleMagnitude
            ? INT64_MIN
            : -static_cast<int64_t>(canceled);

    return basic_bigdec<Allocator>{
        std::move(unscaled),
        scale
    };
}

template <typename Allocator>
bignum_errc from_bigfloat_positive_rounded(
    basic_bigint<Allocator> unscaled,
    uint64_t exponent,
    uint64_t precision,
    basic_bigdec<Allocator>& value)
{
    if (precision == 0)
    {
        return bignum_errc::precison_must_be_positive;
    }

    if (unscaled.is_zero())
    {
        value = {basic_bigint<Allocator>(0), 0};
        return bignum_errc{};
    }

    const bool negative = unscaled < basic_bigint<Allocator>(0);

    if (negative)
        unscaled = -unscaled;

    // decimalOrder = floor(log10(abs(m) * 2^e)).
    const auto decimalOrder = decimal_order(unscaled, exponent);
    if (JSONCONS_UNLIKELY(!decimalOrder))
    {
        return decimalOrder.error();
    }
    // The exact integer already fits the requested
    // significant-digit precision.
    if (static_cast<uint128>(*decimalOrder) + 1 <=
        static_cast<uint128>(precision)) {

        auto result = compact_exact_positive(
            std::move(unscaled), exponent
        );
        if (JSONCONS_UNLIKELY(!result))
        {
            return result.error();
        }
        if (negative)
            result->set_negative(result->unscaled().is_negative() ? false : true);

        value = std::move(*result);
        return bignum_errc{};
    }

    // Number of decimal places to discard.
    uint64_t decimalShift =
        *decimalOrder - (precision - 1);

    auto mantissa = rounded_decimal_mantissa(
        unscaled,
        exponent,
        decimalShift,
        precision
    );

    if (JSONCONS_UNLIKELY(!mantissa))
    {
        return mantissa.error();
    }

    auto rounded = std::move(*mantissa);

    // Rounding can increase the digit count:
    // 999 -> 1000, with precision 3.
    //
    // This power is only precision digits long,
    // never exponent digits long.
    const basic_bigint<Allocator> precisionLimit =
        powb(basic_bigint<Allocator>(10), precision);

    constexpr uint64_t maxNegativeScaleMagnitude =
        uint64_t(1) << 63;

    if (rounded >= precisionLimit) {
        if (rounded.divmod_small(10) != 0)
        {
            return bignum_errc::bigfloat_invalid_rounding_carry;
        }
        if (decimalShift >= maxNegativeScaleMagnitude)
        {
            return bignum_errc::bigfloat_decimal_scale_overflow;
        }
        ++decimalShift;
    }

    // Remove trailing decimal zeros to minimize
    // the resulting unscaled.
    assert(!rounded.is_zero());
    while (rounded.mod_small(10) == 0) {
        rounded.divmod_small(10);
        if (JSONCONS_UNLIKELY(decimalShift >= maxNegativeScaleMagnitude))
        {
            return bignum_errc::bigfloat_decimal_scale_overflow;
        }
        ++decimalShift;
    }

    // scale = -decimalShift.
    // Allow decimalShift == 2^63, which maps
    // exactly to INT64_MIN.

    if (decimalShift > maxNegativeScaleMagnitude)
    {
        return bignum_errc::bigfloat_decimal_scale_overflow;
    }

    if (negative)
        rounded = -rounded;

    const int64_t scale =
        decimalShift == maxNegativeScaleMagnitude
            ? INT64_MIN
            : -static_cast<int64_t>(decimalShift);

    value = basic_bigdec<Allocator> {
        std::move(rounded),
        scale
    };
    return bignum_errc{};
}

template <typename Allocator>
bignum_errc from_bigfloat(basic_bigint<Allocator> unscaled,
    int64_t exponent,
    basic_bigdec<Allocator>& value,
    uint64_t max_decimal_places)
{
    constexpr uint64_t max_scale =
        static_cast<uint64_t>(
            (std::numeric_limits<int64_t>::max)()
        );

    if (max_decimal_places > max_scale)
    {
        return bignum_errc::bigfloat_scale_overflow;
    }

    if (unscaled.is_zero())
    {
        value = basic_bigdec<Allocator>{ basic_bigint<Allocator>(0), 0 };
        return bignum_errc{};
    }

    const bool negative = unscaled < basic_bigint<Allocator>(0);

    if (negative)
    {
        unscaled.set_negative(false);
    }

    if (exponent >= 0) {
        const auto ec = from_bigfloat_positive_rounded(std::move(unscaled),
            static_cast<uint64_t>(exponent),
            max_decimal_places,
            value);
        if (JSONCONS_UNLIKELY(ec != bignum_errc{}))
        {
            return ec;
        }
        if (negative)
        {
            value.set_negative(true);
        }
        return bignum_errc{};
    }

    // Absolute exponent, safe for INT64_MIN.
    uint64_t k =
        static_cast<uint64_t>(-(exponent + 1)) + 1;

    // Cancel powers of 2.
    const uint128 trailing = unscaled.trailing_zero_bits();

    const uint64_t cancel =
        trailing >= static_cast<uint128>(k)
            ? k
            : static_cast<uint64_t>(trailing);

    if (cancel != 0)
        unscaled >>= (cancel);

    k -= cancel;

    // Exact conversion when the scale fits.
    if (k <= max_decimal_places) {
        if (k != 0)
            unscaled *= jsoncons::powb(basic_bigint<Allocator>(5), k);

        if (negative)
            unscaled = -unscaled;

        value = basic_bigdec<Allocator>{
            std::move(unscaled),
            static_cast<int64_t>(k)
        };
        return bignum_errc{};
    }

    // Round to max_decimal_places.
    //
    // m / 2^k * 10^scale
    // = m * 5^scale / 2^(k-scale)

    const uint64_t scale = max_decimal_places;
    const uint64_t shift = k - scale;

    // Conservative early-zero bound:
    // 5^scale < 2^(3*scale).
    //
    // If shift >= bit_length(m) + 3*scale,
    // the rounded result must be zero.
    const uint128 bits = unscaled.bit_length();
    const uint128 bound =
        bits + static_cast<uint128>(3) * scale;

    if (static_cast<uint128>(shift) >= bound) {
        value = basic_bigdec<Allocator>{
            basic_bigint<Allocator>(0),
            static_cast<int64_t>(scale)
        };
        return bignum_errc{};
    }

    // Compute scaled positive magnitude.
    unscaled *= jsoncons::powb(basic_bigint<Allocator>(5), scale);

    // Round unscaled / 2^shift using HALF_EVEN.
    basic_bigint<Allocator> quotient = unscaled;
    quotient >>= (shift);

    const bool halfBit = unscaled.test_bit(shift - 1);
    const bool lowerBits = unscaled.any_low_bits(shift - 1);
    const bool odd = quotient.test_bit(0);

    if (halfBit && (lowerBits || odd))
        quotient += basic_bigint<Allocator>(1);

    if (negative && !quotient.is_zero())
        quotient = -quotient;

    value = basic_bigdec<Allocator> {
        std::move(quotient),
        static_cast<int64_t>(scale)
    };
    return bignum_errc{};
}


template <typename Allocator>
void from_bigfloat(basic_bigint<Allocator> unscaled,
    int64_t exponent,
    basic_bigdec<Allocator>& value,
    uint64_t max_decimal_places,
    std::error_code& ec)
{
    ec = from_bigfloat(
        std::move(unscaled), exponent, value, max_decimal_places);
}

} // namespace jsoncons

#endif // JSONCONS_UTILITY_BIGFLOAT_CONV_HPP
