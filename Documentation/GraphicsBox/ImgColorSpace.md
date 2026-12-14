Color Spaces
============
[Home](../Documentation.md)

Header: ```<Image/ColorSpaces.h>```

 - [RGB Color spaces](#rgb-color-spaces)
 - [Color encoding](#color-encoding)
 - [Spectral Rendering](#spectral-rendering)

## RGB Color spaces

### White point namespaces
```c++
namespace SomeWhitePoint
{
    Math::Vector2f WhitePoint();
}
```
White points are:
| White Point | namespace | x       | y       |
| ----------- | --------- | ------- | ------- |
| D65         | ```D65``` | 0.31270 | 0.32900 |

### Gamut namespaces
```c++
namespace SomeGamutSpace
{
    Math::Vector2f WhitePoint();
    Math::Vector2f Red();
    Math::Vector2f Green();
    Math::Vector2f Blue();

    Math::Matrix4f ToXYZ();
    Math::Matrix4f FromXYZ();
}
```
Gamuts are:
| Gamut   | namespace      | White Point | xR    | yR    | xG    | yG    | xB    | yB    |
| ------- | -------------- | ----------- | ----- | ----- | ----- | ----- | ----- | ----- |
| Rec709  | ```Rec709```   | D65         | 0.64  | 0.33  | 0.30  | 0.60  | 0.15  | 0.06  |
| DCI-P3  | ```DciP3D65``` | D65         | 0.68  | 0.32  | 0.265 | 0.69  | 0.15  | 0.06  |
| Rec2020 | ```Rec2020```  | D65         | 0.708 | 0.292 | 0.17  | 0.797 | 0.131 | 0.046 |

## Color encoding



## Spectral Rendering

