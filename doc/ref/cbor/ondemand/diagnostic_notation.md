### jsoncons::cbor::ondemand::diagnostic_notation

```cpp
#include <jsoncons_ext/cbor/diagnostic_notation.hpp>

access_result<std::string> diagnostic_notation(const cbor_item& item);
```

Produces the CBOR diagnostic notation for an item.

This function does not perform UTF-8 validation. If UTF-8 validation was 
disabled when reading the CBOR data, the resulting string may contain invalid UTF-8.

#### Parameters

Name|Description
----|-----------
`item` |A [cbor_item](cbor_item.md).

#### Return value

On success, an `access_result<std::string>` containing the diagnostic notation.

On failure, an unexpected value of type access_error.

#### Exceptions

May propagate exceptions thrown by operations on `std::string`.

May throw `std::bad_alloc` if allocation of internal stack storage fails when traversing deeply nested items.


