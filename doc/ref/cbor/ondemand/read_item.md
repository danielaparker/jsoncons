### jsoncons::cbor::ondemand::read_item, jsoncons::cbor::ondemand::read_sequence

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

expected<cbor_item, read_error> read_item(
    span<const uint8_t> input,                             
    read_options options = read_options{});                (1)

expected<cbor_sequence, read_error> read_sequence(
    span<const uint8_t> input,                             
    read_options options = read_options{});                (2)

struct cbor_sequence
{
    cbor_item head;            // The first CBOR item
    span<const uint8_t> tail;  // A view of the remaining bytes
};
```

(1) Reads a single CBOR item from input.  Requires input to contain 
exactly one item; trailing bytes result in a `cbor_errc::trailing_data` 
error.  

(2) Reads the first CBOR item from input, leaving the remaining bytes 
unprocessed.  A CBOR sequence can be read by repeatedly calling 
read_sequence on the remaining bytes.  

Both functions validate the structure of the CBOR item, including framing, 
lengths, and container balance, and enforce the maximum nesting depth 
specified by options.  

By default, the UTF-8 encoding of text strings is validated when reading 
CBOR data.  If UTF-8 validation is disabled through options, text strings 
containing invalid UTF-8 are accepted.  The text string access functions 
do not perform UTF-8 validation.  

[Recognized tags](../cbor_tag.md), together with the CBOR major type and additional 
information, are used to determine the logical type (cbor_type) of an 
item.  All tags remain accessible to the caller.  

Neither function checks deterministic encoding, tag-specific semantic 
constraints, uniqueness of map keys, or conformance to application 
schemas.  

A [cbor_item](cbor_item.md) borrows the encoded bytes of the item, and `cbor_sequence::tail` 
borrows the remaining bytes.  The caller is responsible for ensuring that 
the underlying storage remains valid for the lifetime of these objects and 
any child items, spans, or string views obtained from them.  Modifying the 
encoded bytes of an item invalidates the item and any objects obtained 
from it.  

#### Parameters

Name|Description
----|-----------
`input` |A view of the encoded CBOR data.
`options`|The [read_options](read_options.md) specifying the maximum 
permitted nesting depth and whether to validate UTF-8.  

#### Return value

(1) An `expected<cbor_item, read_error>` containing a [cbor_item](cbor_item.md) representing the item read on success, or an unexpected value of type [read_error](../read_error.md).

(2) An `expected<cbor_sequence, read_error>` containing a `cbor_sequence` on success, or an unexpected value of type [read_error](../read_error.md).

Both functions return a `cbor_errc::unexpected_eof` error if input is empty.

`read_error::position()` gives the zero-based byte offset at which reading stopped, relative to the beginning of input.

#### Exceptions

May throw `std::bad_alloc` if allocation of internal stack storage fails.


