### jsoncons::cbor::ondemand::cbor_item::get_bigdecimal, jsoncons::cbor::ondemand::cbor_item::get_bigdecimal_int64_exp

```cpp
access_result<cbor_bigdecimal> get_bigdecimal() const noexcept;                      (1)

struct cbor_bigdecimal
{
    cbor_integer exponent;
    cbor_item mantissa;
};

access_result<cbor_bigdecimal_int64_exp> get_bigdecimal_int64_exp() const noexcept;  (2)

struct cbor_bigdecimal_int64_exp
{
    std::int64_t exponent;
    cbor_item mantissa;
};
```
Acceses a CBOR big decimal value.

#### Return value

(1) On success, the return value holds a value of type `cbor_item::cbor_bigdecimal`
with members `exponent` (a cbor_integer) and `mantissa` (a byte string) that represent the value 
<code>mantissa &times; 10<sup>exponent</sup></code>. 

(2) On success, the return value holds a value of type `cbor_item::cbor_bigdecimal_int64_exp`
with members `exponent` (an int64_t) and `mantissa` (a byte string) that represent the value 
<code>mantissa &times; 10<sup>exponent</sup></code>. 
 
On failure, the return value holds an unexpected value of type [access_error](access_error.md). 

### Examples

#### Access CBOR bigdecimal and convert into your preferred big decimal type

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <iostream>

int main()
{
    const std::vector<uint8_t> data = {
        0xC4, // Tag 4: decimal fraction
        0x82, // Array of 2 elements
        0x24, // Exponent: -5
        0xC3, // Tag 3: negative bignum
        0x4B, // Byte string of 11 bytes
        0x01, 0x05, 0x6E, 0x0F,
        0x36, 0xA6, 0x44, 0x3D,
        0xE2, 0xDF, 0x78
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto bigdecimal_result = (*item_result).get_bigdecimal_int64_exp();
    if (!bigdecimal_result)
    {
        std::cout << bigdecimal_result.error().message() << "\n";
        return 1;
    }

    int64_t exponent = (*bigdecimal_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigdecimal_result).mantissa;


    // Convert into your preferred big decimal type

    jsoncons::bigdec big;
    if (auto integer_result = mantissa.get_integer(); integer_result)
    {
        auto integer = *integer_result;
        jsoncons::bigint n(integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        big = jsoncons::bigdec(n, -exponent);
    }
    else if (auto bignum_result = mantissa.get_bignum())
    {
        auto integer = *bignum_result;
        jsoncons::bigint n(false, integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        big = jsoncons::bigdec{std::move(n), -exponent};
    }

    std::cout << big << "\n";

    return 0;
}
```
Output:
```
-12345678901234567890.12345
```

#### Access CBOR bigdecimal when exponent is outside the range of an `int64_t`

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <iostream>

int main() 
{
    const std::vector<uint8_t> data = {
        0xC4,         // Tag 4: decimal fraction
        0x82,         // Array of 2 elements
        0x24,         // Exponent: -5
        0xC3,         // Tag 3: negative bignum
        0x4B,         // Byte string of 11 bytes
        0x01, 0x05, 0x6E, 0x0F,
        0x36, 0xA6, 0x44, 0x3D,
        0xE2, 0xDF, 0x78
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto bigdecimal_result = (*item_result).get_bigdecimal_int64_exp();
    if (!bigdecimal_result)
    {
        std::cout << bigdecimal_result.error().message() << "\n";
        return 1;
    }

    int64_t exponent = (*bigdecimal_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigdecimal_result).mantissa;


    // Convert into your preferred big decimal type

    jsoncons::bigdec big;
    if (auto integer_result = mantissa.get_integer(); integer_result)
    {
        auto integer = *integer_result;
        jsoncons::bigint n(integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        big = jsoncons::bigdec(n, -exponent);
    }
    else if (auto bignum_result = mantissa.get_bignum())
    {
        auto integer = *bignum_result;
        jsoncons::bigint n(false, integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        big = jsoncons::bigdec{std::move(n), -exponent};
    }

    std::cout << big << "\n";

    return 0;
}
```
Output:
```
exponent is_negative: false, argument: 9223372036854775808
```
