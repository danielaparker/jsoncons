/// Copyright 2013-2026 Daniel Parker
// Distributed under the Boost license, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// See https://github.com/danielaparker/jsoncons for latest version

#ifndef JSONCONS_EXT_CBOR_CBOR_ERROR_HPP
#define JSONCONS_EXT_CBOR_CBOR_ERROR_HPP

#include <string>
#include <system_error>
#include <type_traits>

#include <jsoncons/config/jsoncons_config.hpp>

namespace jsoncons { 
namespace cbor {

enum class cbor_errc
{
    success = 0,
    unexpected_eof,
    source_error,
    reserved_additional_info,
    invalid_bigdecimal,
    bigdec_scale_overflow,
    bigfloat_scale_overflow,
    invalid_bigfloat,
    invalid_utf8,
    too_many_items,
    too_few_items,
    number_too_large,
    stringref_too_large,
    max_nesting_depth_exceeded,
    unmatched_end_array,
    unmatched_end_object,
    invalid_major_type,
    unknown_type,
    illegal_chunked_string,
    invalid_mdarray,
    bad_extents,
    bigfloat_to_bigdec_failed,
    max_dimensions_exceeded,
    trailing_data,
    bigfloat_shift_too_large,
    bigfloat_precision_overflow,
    bigfloat_decimal_exponent_overflow,
    precison_must_be_positive,
    bigfloat_invalid_rounding_carry,
    bigfloat_decimal_scale_overflow,
    expected_unsigned_integer,
    invalid_mdarray_header,
    float128_not_supported,
    length_too_large
};

class cbor_error_category_impl
   : public std::error_category
{
public:
    const char* name() const noexcept override
    {
        return "jsoncons/cbor";
    }
    std::string message(int ev) const override
    {
        switch (static_cast<cbor_errc>(ev))
        {
            case cbor_errc::unexpected_eof:
                return "Unexpected end of file";
            case cbor_errc::reserved_additional_info:
                return "Additional-information values 28-30 are reserved";
            case cbor_errc::source_error:
                return "Source error";
            case cbor_errc::invalid_bigdecimal:
                return "Invalid BigDecimal value";
            case cbor_errc::bigdec_scale_overflow:
                return "bigdec scale overflow";
            case cbor_errc::bigfloat_scale_overflow:
                return "bigfloat scale overflow";
            case cbor_errc::invalid_bigfloat:
                return "Invalid bigfloat value";
            case cbor_errc::bigfloat_to_bigdec_failed:
                return "CBOR bigfloat requires an impractically large decimal mantissa";
            case cbor_errc::max_dimensions_exceeded:
                return "Maximum number of dimensions exceeded.";
            case cbor_errc::invalid_utf8:
                return "Illegal UTF-8 encoding in text string";
            case cbor_errc::too_many_items:
                return "Too many items were added to a CBOR map or array of known length";
            case cbor_errc::too_few_items:
                return "Too few items were added to a CBOR map or array of known length";
            case cbor_errc::number_too_large:
                return "Number exceeds implementation limits";
            case cbor_errc::stringref_too_large:
                return "stringref exceeds stringref map size";
            case cbor_errc::max_nesting_depth_exceeded:
                return "Data item nesting exceeds limit in options";
            case cbor_errc::unmatched_end_object:
                return "Unmatched end object";
            case cbor_errc::unmatched_end_array:
                return "Unmatched end array";
            case cbor_errc::unknown_type:
                return "Unknown type in input";
            case cbor_errc::invalid_major_type:
                return "Invalid major type in input";
            case cbor_errc::illegal_chunked_string:
                return "An illegal type was found while parsing an indefinite length string";
            case cbor_errc::invalid_mdarray:
                return "Invalid multi-dimensional array.";
            case cbor_errc::bad_extents:
                return "Product of extents does not match number of elements.";
            case cbor_errc::trailing_data:
                return "Trailing bytes after the end of a CBOR item";
            case cbor_errc::bigfloat_shift_too_large:
                return "bigfloat shift count exceeds the supported range.";
            case cbor_errc::bigfloat_precision_overflow:
                return "bigfloat precision_overflow";
            case cbor_errc::bigfloat_decimal_exponent_overflow:
                return "bigfloat decimal exponent exceeds supported range";
            case cbor_errc::precison_must_be_positive:
                return "Precision must be positive.";
            case cbor_errc::bigfloat_invalid_rounding_carry:
                return "bigfloat decimal rounding produced an invalid carry.";
            case cbor_errc::bigfloat_decimal_scale_overflow:
                return "bigfloat decimal scale overflow.";
            case cbor_errc::expected_unsigned_integer:
                return "Expected an unsigned integer.";
            case cbor_errc::invalid_mdarray_header:
                return "Invalid multi-dimensional array header.";
            case cbor_errc::float128_not_supported:
                return "float128 typed array is not supported.";              
            case cbor_errc::length_too_large:
                return "The length of a text or byte string exceeds the payload limit.";              
            default:
                return "Unknown CBOR parser error";
        }
    }
};

inline
const std::error_category& cbor_error_category() noexcept
{
  static cbor_error_category_impl instance;
  return instance;
}

inline 
std::error_code make_error_code(cbor_errc e) noexcept
{
    return std::error_code(static_cast<int>(e),cbor_error_category());
}


} // namespace cbor
} // namespace jsoncons

namespace std {
    template<>
    struct is_error_code_enum<jsoncons::cbor::cbor_errc> : public true_type
    {
    };
} // namespace std

#endif
