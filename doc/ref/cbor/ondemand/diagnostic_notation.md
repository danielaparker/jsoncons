### jsoncons::cbor::ondemand::diagnostic_notation

```cpp
#include <jsoncons_ext/cbor/diagnostic_notation.hpp>

access_result<void> diagnostic_notation(const cbor_item& item, std::string& str);
```

Produces the CBOR diagnostic notation for an item.

#### Parameters

Name|Description
----|-----------
`item` |A [cbor_item](cbor_item.md).
`str`|Output

#### Return value

An `access_result<void>` indicating success or containing an unexpected value of type [access_error](access_error.md).

#### Exceptions

May throw `std::bad_alloc` if string allocation fails.


