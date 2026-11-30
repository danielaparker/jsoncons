### jsoncons::cbor::ondemand::get_bigfloat, jsoncons::cbor::ondemand::get_bigfloat_int64_exp

```cpp
access_result<cbor_item::cbor_bigfloat_int64_exp> get_bigfloat_int64_exp() const noexcept;
```
Acceses a CBOR big decimal value.

#### Return value

On success, the return value holds a value of type `cbor_item::cbor_bigfloat_int64_exp`
with members `exponent` and `mantissa`   
that represent the value mantissa &times; 2<sup>exponent</sup>. 
 
On failure, the return value holds a value of type [access_error](access_error.md). 

### Examples

#### Access CBOR bigfloat

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>

int main()
{
    const std::vector<uint8_t> data = {
    0xC5, // Tag 5: bigfloat
    0x82, // Array of 2 elements
    0x20, // Exponent: -1
    0xC2, // Tag 2: positive bignum mantissa
    0x49, // Byte string of length 9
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

