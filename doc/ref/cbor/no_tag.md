### jsoncons::cbor::no_tag

```cpp
#include <jsoncons_ext/cbor/cbor_common.hpp>

constexpr std::uint64_t no_tag = std::uint64_t(-1);   
```

A sentinel value indicating the absence of a CBOR tag. Equal to the maximum value of uint64_t.

Declared inline constexpr when compiling with C++17 or later, and constexpr otherwise.

#### Notes

Although this value is reserved as a CBOR tag number, it can occur in 
encoded CBOR data.  Consequently, a return value of `no_tag` does not 
necessarily indicate that a tag view is empty.  Use `empty()` to determine 
whether a tag view contains any tags.  

#### See also

[cbor_tag](cbor_tag.md)

[tag_view](ondemand/tag_view.md)

[reverse_tag_view](ondemand/reverse_tag_view.md)
