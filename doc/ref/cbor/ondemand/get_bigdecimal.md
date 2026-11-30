### jsoncons::cbor::ondemand::get_bigdecimal

```cpp
access_result<std::pair<std::int64_t,cbor_item>> get_bigdecimal() const noexcept;
```
Acceses a CBOR big decimal value.

#### Return value

On success, the return value holds a value of type `std::pair<std::int64_t,cbor_item>`
such that `first` is the exponent and `second` is a `cbor_item`  
that represents the mantissa. 
 
On failure, the return value holds a value of type [access_error](access_error.md). 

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
    auto bigdecimal_result = (*item_result).get_bigdecimal();
    if (!bigdecimal_result)
    {
        std::cout << bigdecimal_result.error().message() << "\n";
        return 1;
    }

    int64_t exponent = (*bigdecimal_result).first;
    cbor::ondemand::cbor_item mantissa = (*bigdecimal_result).second;


    // Convert into your preferred big decimal type

    jsoncons::bigdec bigd;
    if (auto integer_result = mantissa.get_integer(); integer_result)
    {
        cbor::ondemand::cbor_integer integer = *integer_result;
        jsoncons::bigint n(integer.argument);
        if (integer.is_negative)
        {
            n = -1 - n;
        }
        bigd = jsoncons::bigdec{jsoncons::bigint(integer.argument), -exponent};
    }
    else if (auto n = mantissa.get_bignum())
    {
        bigd = jsoncons::bigdec{jsoncons::bigint((*n).is_negative, (*n).argument), -exponent};
    }

    std::cout << bigd << "\n";

    return 0;
}
```
Output:
```
18446744073709551616
```
