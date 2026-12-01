### jsoncons::cbor::ondemand::cbor_type

```cpp
#include <jsoncons_ext/cbor/cbor_ondemand.hpp>

enum class cbor_type : uint8_t
{
    integer          = 0,
    byte_string      = 0x40,
    text_string      = 0x60,
    array            = 0x80,
    map              = 0xa0,
    boolean          = 0xf5,
    null             = 0xf6,
    undefined        = 0xf7,
    float16          = 0xf9,
    float32          = 0xfa,
    float64          = 0xfb,
    bignum           = 0xfc,
    bigdecimal       = 0xfd,
    bigfloat         = 0xfe,
    simple           = 0xe0,
};                   
``

The enum `cbor_type` groups and splits CBOR major types using additional information and the innermost tag 
to present a logical type mapping. You can still access a [cbor_item](cbor_item.md)'s raw CBOR type 
information using the `major_type()`, `additional_info()`, `tags()` and `reverse_tags()` functions.  

### Mapping rules

<table border="0">
<thead>
<tr>
  <th>CBOR Major Type</th>
  <th>cbor_type</th>
  <th>Mapping rule</th>
</tr>
</thead>
<tbody>
<tr>
  <td>0: Unsigned Integer<br>1: Negative Integer</td>
  <td><code>integer</code></td>
  <td>Both Major Types 0 and 1 map to <strong>integer</strong></td>
</tr>
<tr>
  <td>2: Byte String</td>
  <td><code>byte_string</code><br><code>bignum</code></td>
  <td>Major Type 2 is split into distinct cbor_type constants based on the innermost tag</td>
</tr>
<tr>
  <td>3: Text String</td>
  <td><code>text_string</code></td>
  <td>Direct match</td>
</tr>
<tr>
  <td>4: Array</td>
  <td><code>array</code><br><code>bigdecimal</code><br><code>bigfloat</code></td>
  <td>Major Type 4 is split into distinct cbor_type constants based on the innermost tag</td>
</tr>
<tr>
  <td>5: Map</td>
  <td><code>map</code></td>
  <td>Direct match</td>
</tr>
<tr>
  <td>6: Tag</td>
  <td>n/a</td>
  <td>Excluded</td>
</tr>
<tr>
  <td>7: Simple</td>
  <td><code>simple</code><br><code>boolean</code><br><code>null</code><br><code>undefined</code><br><code>float16</code><br><code>float32</code/><br><code>float64</code></td>
  <td>Major Type 7 is split into distinct cbor_type constants based on the 5-bit Additional Information field.</td>
</tr>
</tbody>
</table>

