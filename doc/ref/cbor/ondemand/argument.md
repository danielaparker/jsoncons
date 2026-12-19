### jsoncons::cbor::ondemand::cbor_item:argument

```cpp
uint64_t argument() const noexcept;
```

Returns the decoded CBOR argument associated with the item's major type 
(see RFC 8949, Section 3).  


The interpretation of the argument depends on the underlying CBOR 
representation, excluding any leading tags. 
 
CBOR representation   | Interpretation
----------------------|----------------
Unsigned integer      |The integer value.
Negative integer      |The unsigned argument n, representing the integer value ?1 ? n.
Definite-length byte string |The length of the byte string in bytes.
Definite-length text string |The length of the UTF-8 encoded text string in bytes.
Definite-length array       |The number of elements.
Definite-length map         |The number of key-value pairs.
Indefinite-length byte string, text string, array, or map|Zero.
Simple value                |The simple value number.
Half-precision floating-point value|The 16-bit floating-point bit pattern.
Single-precision floating-point value|The 32-bit floating-point bit pattern.
Double-precision floating-point value|The 64-bit floating-point bit pattern.

#### Return value

The decoded argument as a uint64_t, or zero if the item is indefinite-length.

#### Notes

For indefinite-length items, the returned value of zero does not indicate 
that the item is empty.  Use `indefinite()` to distinguish between 
definite-length and indefinite-length representations.  

For tagged items, the argument is that of the underlying CBOR item, not a 
tag number.  Use [tags()](tags.md) or [reverse_tags()](tags.md) to access the leading tag 
numbers.  
