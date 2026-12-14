Image Operations
================
[Home](../Documentation.md)

Header: ```<Image/ImageOps.h>```

## Image read / write

```c++
// 8 bit images
float BufferRead(ImageBuffer<uint8_t> image, uint32_t x, uint32_t y);
Vector2f BufferRead(ImageBuffer<Vector2t<uint8_t>> image, uint32_t x, uint32_t y);
Vector3f BufferRead(ImageBuffer<Vector3t<uint8_t>> image, uint32_t x, uint32_t y);
Vector4f BufferRead(ImageBuffer<Vector4t<uint8_t>> image, uint32_t x, uint32_t y);
```

```c++
// 8 bit images
void BufferWrite(ImageBuffer<uint8_t> image, uint32_t x, uint32_t y, float value);
void BufferWrite(ImageBuffer<Vector2t<uint8_t>> image, uint32_t x, uint32_t y, Vector2f value);
void BufferWrite(ImageBuffer<Vector3t<uint8_t>> image, uint32_t x, uint32_t y, Vector3f value);
void BufferWrite(ImageBuffer<Vector4t<uint8_t>> image, uint32_t x, uint32_t y, Vector4f value);
```

## Image sampling