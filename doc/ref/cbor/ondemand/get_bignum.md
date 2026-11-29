### jsoncons::cbor::ondemand::get_bignum

```cpp
access_result<std::pair<bool,jsoncons::span<const uint8_t>>> get_bignum() const noexcept;
```

Returns a bignum if found.

### Examples

#### Access CBOR bignum and convert into your preferred type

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
    jsoncons::span<const uint8_t> bytes = (*result).second;

    // Convert into your preferred big integer type
    jsoncons::bigint big(false, bytes);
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
