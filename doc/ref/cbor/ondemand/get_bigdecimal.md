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
0xC2, // Tag 2: positive bignum
0x49, // Byte string of 9 bytes
0x01, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00
    };

    auto item = cbor::ondemand::read_item(data);
    assert(item);
    auto result = (*item).get_bignum();
    if (!result)
    {
        std::cout << result.error().message() << "\n";
        return 1;
    }

    bool is_negative = (*result).first;
    jsoncons::span<const uint8_t> magnitude = (*result).second;

    // Convert into your preferred big integer type
    jsoncons::bigint big(false, magnitude);
    if (is_negative)
    {
        big = -1 - big;  // This is just how CBOR does it
    }

    std::cout << big << "\n";

    return 0;
}
```
Output:
```
18446744073709551616
```
