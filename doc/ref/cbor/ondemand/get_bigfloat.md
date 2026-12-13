### jsoncons::cbor::ondemand::cbor_item::get_bigfloat, jsoncons::cbor::ondemand::cbor_item::get_bigfloat_int64_exp

```cpp
access_result<cbor_bigfloat> get_bigfloat() const noexcept;                      (1)

struct cbor_bigfloat
{
    cbor_integer exponent;
    cbor_item mantissa;
};

access_result<cbor_item::cbor_bigfloat_int64_exp> get_bigfloat_int64_exp() const noexcept;  (2)

struct cbor_bigfloat_int64_exp
{
    std::int64_t exponent;
    cbor_item mantissa;
};
```
Acceses a CBOR big decimal value.

#### Return value

(1) On success, the return value holds a value of type `cbor_item::cbor_bigfloat`
with members `exponent` (a cbor_integer) and `mantissa` (a byte string) that represent the value 
<code>mantissa &times; 2<sup>exponent</sup></code>. 

(2) On success, the return value holds a value of type `cbor_item::cbor_bigfloat_int64_exp`
with members `exponent` (an int64_t) and `mantissa` (a byte string) that represent the value 
<code>mantissa &times; 2<sup>exponent</sup></code>. 
 
On failure, the return value holds an unexpected value of type [access_error](access_error.md). 

### Examples

#### Access CBOR bigfloat 

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>

int main()
{
    const std::vector<uint8_t> data = {
        0xC5,         // Tag 5: bigfloat
        0x82,         // Array of 2 elements
        0x20,         // Exponent: -1
        0xC2,         // Tag 2: positive bignum mantissa
        0x49,         // Byte string of length 9
        0x01, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00 // Mantissa: 2^64 (big-endian)
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto bigfloat_result = (*item_result).get_bigfloat();
    if (!bigfloat_result)
    {
        std::cout << bigfloat_result.error().message() << "\n";
        return 1;
    }

    return 0;
}
```

#### Access CBOR bigfloat when exponent is outside the range of an `int64_t`

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>

int main()
{
    std::vector<uint8_t> data = {
        0xc5,         // Tag 5 (bigfloat)
        0x82,         // Array of 2 elements
        0x3b,         // Major Type 1, 8-byte argument
        0x80, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, // Exponent: -1 - 2^63
        0x01          // Mantissa: 1
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto bigfloat_result = (*item_result).get_bigfloat();
    if (!bigfloat_result)
    {
        std::cout << bigfloat_result.error().message() << "\n";
        return 1;
    }

    cbor::ondemand::cbor_item::cbor_integer exponent = (*bigfloat_result).exponent;
    cbor::ondemand::cbor_item mantissa = (*bigfloat_result).mantissa;

    std::cout << std::boolalpha << "exponent is_negative: " << exponent.is_negative << ", argument: " << exponent.argument << "\n";

    return 0;
}
```

Output:

exponent is_negative: true, argument: 9223372036854775808

