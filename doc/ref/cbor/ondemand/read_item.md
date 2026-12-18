### jsoncons::cbor::ondemand::read_item, jsoncons::cbor::ondemand::read_sequence

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

expected<cbor_item, read_error> read_item(
    span<const uint8_t> input,                             
    int max_nesting_depth = default_max_nesting_depth);    (1)

expected<cbor_sequence, read_error> read_sequence(
    span<const uint8_t> input,                             
    int max_nesting_depth = default_max_nesting_depth);    (2)
```

(1) Scans a single CBOR item in input. Requires input to contain exactly one item; 
trailing bytes result in a `cbor_errc::trailing_data error`.

(2) Scans the first CBOR item in input, leaving the remaining bytes unprocessed. 
A CBOR sequence can be read by repeatedly calling `read_sequence` on the remaining bytes.
Scanning validates the structure of the CBOR item, including framing, lengths, 
container balance, and the configured nesting limit.

UTF-8 encoding of text strings is not validated during scanning.
Validation is performed on the first call to any of the text string access 
functions (`get_string`, `get_u8string`, or `copy_string`) on an item.  
Once successfully validated, the text string is not revalidated on 
subsequent calls.  

Recognized tags, together with the CBOR major type and additional 
information, are used to determine the [cbor_type](cbor_type.md) of an 
item.  All tags remain accessible to the caller.  

Scanning does not check deterministic encoding, tag-specific semantic 
constraints, uniqueness of map keys, or conformance to application 
schemas.  

A `cbor_item` borrows the scanned bytes, and `cbor_sequence::tail` borrows the 
remaining bytes.  The caller is responsible for ensuring that the 
underlying storage remains valid for the lifetime of these objects and any 
child items, spans, or string views obtained from them.  Modifying the 
scanned bytes invalidates the item and any objects obtained from it.  

#### Parameters

Name|Description
----|-----------
input |A view of the encoded CBOR data.
`max_nesting_depth`|The maximum permitted nesting depth.

#### Return value

(1) An `expected<cbor_item, read_error>` containing the scanned [cbor_item](cbor_item.md) on success, or an unexpected value of type [read_error](../read_error.md).

(2) An `expected<cbor_sequence, read_error>` containing a `cbor_sequence` on success, or an unexpected value of type [read_error](../read_error.md).

`cbor_sequence` is defined as follows:

```cpp
struct cbor_sequence
{
    cbor_item head; 
    span<const uint8_t> tail;
};
```
`head` contains the scanned item, and `tail` is a view of the remaining bytes in the input.

Both functions return a `cbor_errc::unexpected_eof error` if input is empty.

`read_error::position()` gives the zero-based byte offset at which scanning stopped, relative to the beginning of input.

#### Exceptions

May throw `std::bad_alloc` if allocation of internal stack storage fails.


