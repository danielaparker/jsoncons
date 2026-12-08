### jsoncons::cbor::ondemand::as_array

```cpp
access_result<cbor_item::array_view> as_array() const noexcept;
```
Returns an array view of a cbor item.

#### Return value

On success, the return value holds a value of type `cbor_item::array_view`.

On failure, the return value holds a value of type [access_error](access_error.md). 

### Examples

#### Access indexed value

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>

int main()
{
    const std::vector<uint8_t> data = {
0x83,       // Array with 3 elements
0x01,       // Value: 1
0x02,       // Value: 2
0x03        // Value: 3
    };

    auto item_result = cbor::ondemand::read_item(data);
    if (!item_result)
    {
        return 1;
    }
    auto array_view = (*item_result).as_array();
    if (auto index_result = array_view.at(2u); index_result)
    {
        if (auto val_result = (*index_result).get_uint64(); val_result)
        {
            std::cout << "(1) " << *val_result << "\n";
        }
    }
    else
    {
        std::cout << "(1) " << index_result.error().message() << "\n";
    }
    if (auto index_result = array_view.at(4u); index_result)
    {
        if (auto val_result = (*index_result).get_uint64(); val_result)
        {
            std::cout << "(2) " << *val_result << "\n";
        }
    }
    else
    {
        std::cout << "(2) " << index_result.error().message() << "\n";
    }

    return 0;
}
```
Output:
```
(1) 3
(2) Result out of range
```


