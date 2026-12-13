### jsoncons::cbor::ondemand::cbor_item::get_multi_dim_array

```cpp
access_result<cbor_multi_dim_array> get_multi_dim_array() const noexcept;

struct cbor_multi_dim_array
{
    array_layout layout;
    cbor_item shape;
    cbor_item elements;
};
```

#### Return value

On success, the return value holds a value of type `cbor_item::cbor_multi_dim_array`. 

On failure, the return value holds an unexpected value of type [access_error](access_error.md). 

### Examples

#### Copy a tag 0x52 typed array (big-endian IEEE 754 64-bit floating-point), encoded as an indefinite-length byte string with three chunks,
into a caller provided container

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
0xD8, 0x28,             // Tag 40: row-major
0x82,                   // Array of 2 elements
0x82, 0x02, 0x03,       // Dimensions [2, 3]
0xD8, 0x52,             // Tag 82: float64 BE
0x58, 0x30,             // Byte string: 48 bytes

0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 1.0
0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 2.0
0x40, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 3.0
0x40, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 4.0
0x40, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 5.0
0x40, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 6.0
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    assert(item_result);
    auto item = *item_result;
    assert(item.type() == cbor::ondemand::cbor_type::multi_dim_array);

    auto value_result = item.get_multi_dim_array();
    assert(value_result);

    auto value = *value_result;

    assert(value.layout == cbor::array_layout::row_major);
    std::vector<uint64_t> shape;
    for (auto child : value.shape.children())
    {
        auto r = child.get_uint64();
        assert(r);
        shape.push_back(*r);
    }
    std::vector<uint64_t> expected_shape = {
        2,  
        3   
    };
    assert(shape == expected_shape);

    assert(value.elements.is_typed_array());
    assert(value.elements.element_type() == cbor::typed_array_type::float64);
    std::vector<double> elements;
    value.elements.copy_typed_array(elements);

    for (std::size_t i = 0; i < elements.size(); ++i)
    {
        if (i > 0)
        {
            std::cout << ", ";
        }
        std::cout << elements[i];
    }
    return 0;
}
```
Output:
```
1, 2, 3, 4, 5, 6
```

#### Same example except with tag 1040 (column major storage)

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>
#include <iostream>
#include <cassert>

int main()
{
    const std::vector<uint8_t> data = {
0xD9, 0x04, 0x10,       // Tag 1040: column-major
0x82,                   // Classical array of 2 elements
0x82, 0x02, 0x03,       // Dimensions [2, 3]
0xD8, 0x52,             // Tag 82: float64 BE
0x58, 0x30,             // Byte string: 48 bytes

0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 1.0
0x40, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 4.0
0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 2.0
0x40, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 5.0
0x40, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 3.0
0x40, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 6.0
    };

    auto item_result = cbor::ondemand::read_item(jsoncons::span<const uint8_t>(data));
    assert(item_result);
    auto item = *item_result;
    assert(item.type() == cbor::ondemand::cbor_type::multi_dim_array);

    auto value_result = item.get_multi_dim_array();
    assert(value_result);

    auto value = *value_result;

    assert(value.layout == cbor::array_layout::column_major);
    assert(cbor::typed_array_type::float64 == value.elements.element_type());
    std::vector<uint64_t> shape;
    for (auto child : value.shape.children())
    {
        auto r = child.get_uint64();
        assert(r);
        shape.push_back(*r);
    }
    std::vector<uint64_t> expected_shape = {
        2,  
        3   
    };
    assert(shape == expected_shape);

    assert(value.elements.is_typed_array());
    assert(value.elements.element_type() == cbor::typed_array_type::float64);
    std::vector<double> elements;
    value.elements.copy_typed_array(elements);

    for (std::size_t i = 0; i < elements.size(); ++i)
    {
        if (i > 0)
        {
            std::cout << ", ";
        }
        std::cout << elements[i];
    }
    return 0;
}
```
Output:
```
1, 4, 2, 5, 3, 6
```

