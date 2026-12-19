### jsoncons::cbor::ondemand::cbor_item::get_full_integer

```cpp
access_result<cbor_integer> get_full_integer() const noexcept;

struct cbor_integer
{
    bool is_negative;
    std::uint64_t argument;
};
```

#### Return value

On success, the return value holds a value of type `cbor_item::cbor_integer`
with members `is_negative` and `argument` that represents an integer. 
`argument` is a 64 bit unsigned integer value. 

If `is_negative` is true, the value of the signed integer is `-1 - argment`.
 
On failure, the return value holds an unexpected value of type [access_error](access_error.md). 

### Examples

#### Access CBOR integer

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <iostream>

int main()
{
    const std::vector<uint8_t> data = {
        0x3B, // Major type 1: negative integer, 8-byte argument
        0x80, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, // Exponent: -2^63 - 1 (-9223372036854775809)
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        std::cout << item_result.error().message() << "\n";
        return 1;
    }

    auto int64_result = (*item_result).get_int64();
    if (!int64_result)
    {
        // Fails - ?9223372036854775809 is ouside the range of int64_t
        std::cout << "(1) " << int64_result.error().message() << "\n";
    }

    auto integer_result = (*item_result).get_full_integer();
    if (!integer_result)
    {
        std::cout << integer_result.error().message() << "\n";
        return 1;
    }

    std::cout << "(2) is_negative: " << (*integer_result).is_negative << ", argument: " << (*integer_result).argument << "\n";

    // Convert into your preferred big integer type
    jsoncons::bigint big((*integer_result).argument);
    if ((*integer_result).is_negative)
    {
        big = -1 - big;  // This is just how CBOR does it
    }

    std::cout << "(3) " << big << "\n";

    return 0;
}
```
Output:
```
(1) Result out of range
(2) is_negative: 1, argument: 9223372036854775808
(3) -9223372036854775809
```
