### jsoncons::cbor::ondemand::cbor_item::get_bignum

```cpp
access_result<cbor_bignum> get_bignum() const noexcept;

struct cbor_bignum
{
    bool is_negative;
    jsoncons::span<const uint8_t> argument;
};
```

#### Return value

On success, the return value holds a value of type `cbor_item::cbor_bignum`
with members `is_negative` and `argument` that represent a bignum.
'argument` is a byte string that represents an unsigned integer 
in big-endian order. 

If `is_negative` is true, the value of the signed integer is `-1 - argment`.
 
On failure, the return value holds an unexpected value of type [access_error](access_error.md). 

### Examples

#### Access CBOR bignum and convert into your preferred big integer type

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

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }
    auto bignum_result = (*item_result).get_bignum();
    if (!bignum_result)
    {
        std::cout << bignum_result.error().message() << "\n";
        return 1;
    }

    // Convert into your preferred big integer type
    jsoncons::bigint big(false, (*bignum_result).argument);
    if ((*bignum_result).is_negative)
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
