### jsoncons::cbor::ondemand::cbor_item::get_bigfloat, jsoncons::cbor::ondemand::cbor_item::get_bigfloat_full_exp

```cpp
access_result<cbor_item::cbor_bigfloat> get_bigfloat() const noexcept;         (1)

struct cbor_bigfloat
{
    std::int64_t exponent;
    cbor_item mantissa;
};

access_result<cbor_bigfloat_full_exp> get_bigfloat_full_exp() const noexcept;  (2)

struct cbor_bigfloat_full_exp
{
    cbor_integer exponent;
    cbor_item mantissa;
};
```
Acceses a CBOR big decimal value.

#### Return value

(1) On success, the return value holds a value of type `cbor_item::cbor_bigfloat`
with members `exponent` (an int64_t) and `mantissa` (a byte string) that represent the value 
<code>mantissa &times; 2<sup>exponent</sup></code>. 

(2) On success, the return value holds a value of type `cbor_item::cbor_bigfloat_full_exp`
with members `exponent` (a cbor_integer) and `mantissa` (a byte string) that represent the value 
<code>mantissa &times; 2<sup>exponent</sup></code>. 
 
On failure, the return value holds an unexpected value of type [access_error](access_error.md). 

### Examples

#### Access CBOR bigfloat 

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <jsoncons/utility/bigdec.hpp>
#include <jsoncons/utility/bigfloat_conv.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
        0xC5, // Tag 5: bigfloat
        0x82, // Array of 2 elements
        0x22, // Exponent: -3
        0xC2, // Tag 2: positive bignum significand
        0x49, // Byte string of length 9
        0x01, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x01 // Significand: 2^64 + 1
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto bigfloat_result = item.get_bigfloat();
    if (!bigfloat_result)
    {
        std::cout << bigfloat_result.error().message() << "\n";
        return 1;
    }

    int64_t exponent = (*bigfloat_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigfloat_result).mantissa;

    // Convert into your preferred big number type

    jsoncons::bigdec big;
    if (auto integer_result = mantissa.get_full_integer(); integer_result)
    {
        auto integer = *integer_result;
        jsoncons::bigint n(integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        auto result = jsoncons::from_bigfloat(n, exponent, big, 34);
        assert(result);
    }
    else if (auto bignum_result = mantissa.get_bignum())
    {
        auto integer = *bignum_result;
        jsoncons::bigint n(false, integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        auto result = jsoncons::from_bigfloat(std::move(n), exponent, big, 34);
        assert(result);
    }

    std::cout << big << "\n";
}
```
Output:
```
2305843009213693952.125
```

#### Access CBOR bigfloat when exponent is outside the range of an `int64_t`

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>

int main()
{
    std::vector<uint8_t> data = {
        0xc5, // Tag 5 (bigfloat)
        0x82, // Array of 2 elements
        0x3b, // Major Type 1, 8-byte argument
        0x80, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, // Exponent: -1 - 2^63
        0x01  // Mantissa: 1
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto item = *item_result;

    auto bigfloat_result = item.get_bigfloat_full_exp();
    if (!bigfloat_result)
    {
        std::cout << bigfloat_result.error().message() << "\n";
        return 1;
    }

    cbor::ondemand::cbor_item::cbor_integer exponent = (*bigfloat_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigfloat_result).mantissa;

    std::cout << std::boolalpha << "exponent is_negative: " << exponent.is_negative << ", argument: " << exponent.argument << "\n";
    std::cout << std::noboolalpha;
}
```

Output:
```
exponent is_negative: true, argument: 9223372036854775808
```
