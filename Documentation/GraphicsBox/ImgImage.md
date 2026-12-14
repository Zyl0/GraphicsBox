Image
======
[Home](../Documentation.md)

Header: ```<Image/Image.h>```

```Image::Type ```
| Type                       | Primitive Type  | Size (Byte) |
| -------------------------- | --------------- | ----------- |
| ```Image::UnsignedByte```  | ```uint8_t```   | 1           |
| ```Image::Byte```          | ```int8_t```    | 1           |
| ```Image::UnsignedShort``` | ```uint16_t```  | 2           |
| ```Image::Short```         | ```int16_t```   | 2           |
| ```Image::UnsignedInt```   | ```uint32_t```  | 4           |
| ```Image::Int```           | ```int32_t```   | 4           |
| ```Image::Float```         | ```float```     | 4           |
| ```Image::Double```        | ```double```    | 8           |

```Image::Layout ```

```Image::Encoding ```


```c++
struct Image
{
    enum Layout : uint8_t
    {
        R = 0,
        RG,
        RGB,
        BGR,
        RGBA,
        ARGB,
        ABGR
    };

    enum Encoding : uint8_t
    {
        // Normalized Data
        Linear = 0,
        
        // sRGB encoded Data
        sRGB,
        
        // PQ encoded Data
        PQ,
        
        // LogC encoded Data
        LogC,
        
        // Raw Data (like linear but not normalized)
        Unencoded
    };
}
```