### jsoncons::cbor::ondemand::diagnostic_notation

```cpp
#include <jsoncons_ext/cbor/diagnostic_notation.hpp>

std::string diagnostic_notation(const cbor_item& item);
```

Produces the CBOR diagnostic notation for an item.  All tags are included in 
the diagnostic notation without interpreting their semantic content.

This function does not perform UTF-8 validation. If UTF-8 validation was 
disabled when reading the CBOR data, the resulting string may contain invalid UTF-8.

#### Parameters

Name|Description
----|-----------
`item` |A [cbor_item](cbor_item.md).

#### Return value

A `std::string` containing the diagnostic notation.

#### Exceptions

May propagate exceptions thrown by operations on `std::string`.

May throw std::bad_alloc if allocation of internal traversal stack storage fails.

#### Complexity

Auxiliary space is linear in the nesting depth of the item, excluding storage for the resulting string.


