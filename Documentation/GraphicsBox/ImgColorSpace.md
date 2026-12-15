Color Spaces
============
[Home](../Documentation.md)

Header: ```<Image/ColorSpaces.h>```

 - [XYZ Color space](#cie-xyz-color-space)
 - [xyY Chromatic space](#cie-xyy-chromatic-space)
 - [RGB Color spaces](#rgb-color-spaces)
 - [Color encoding](#color-encoding)
 - [Spectral Rendering](#spectral-rendering)

## CIE XYZ Color space

The serves as an intermediate color space to go from one representation to another (RGB, xyY, wavelengh, etc).

From XYZ, it is possible to go to the [xyY Chromatic space](#cie-xyy-chromatic-space) using the following transfer functions:
```c++
Math::Vector3f XYZ::ToxyY(const Math::Vector3f& XYZ, const Math::Vector2f& whitePoint);
Math::Vector3d XYZ::ToxyY(const Math::Vector3d& XYZ, const Math::Vector2d& whitePoint);
```

From XYZ, it is possible to go to any [RGB Color spaces](#rgb-color-spaces), method described in the coresponding sections.

## CIE xyY chromatic space

The CIE chromatic space represent a color in a 2D plane, a third Y component represent the luminance.

From the xyY chromatic space, it is possible to go to the [XYZ Color space](#cie-xyz-color-space) using the following transfer functions:
```c++
Math::Vector3f xyY::ToXYZ(const Math::Vector3f& xyY);
Math::Vector3d xyY::ToXYZ(const Math::Vector3d& xyY);
    
Math::Vector3f xyY::ToXYZ(const Math::Vector2f& xy, float Y);
Math::Vector3d xyY::ToXYZ(const Math::Vector2d& xy, double Y);
```

## RGB Color spaces

A RGB color space is a representation of a color in a 3D space where each primitives represent one of the following colors: Red, Green and BLue.

There are multiple RGB color spaces defined by 4 chromacities points (R, G, B, WhitePoint) and a brightness (Y). To go from a given RGB color space to the [XYZ Color space](#cie-xyz-color-space), using the following function allows to build a transform matrix from this RGB to XYZ. To go from XYZ to said RGB color space, use the inverse transform matrix.

```c++
Math::Matrix3f CalculateRGBtoXYZMatrix( Math::Vector2f chromaRed, Math::Vector2f chromaGreen, Math::Vector2f chromaBlue, Math::Vector2f chromaWhite = /*D65*/, float YLuma = /*1.0*/ );
```

This allows to build transform matrix from one RGB color space to another, as long as the white point (chromacity point WhitePoint) stays the same between the two RGB color spaces. If that is not the case, see the [White Point Chromatic Adaptation](#white-point-chromatic-adaptation) section to build a Chromatic Adaptation matrix that would sit between the srcRGB to XYZ matrix and the XYZ to dstRGB matrix.

The following functions are here to help evaluating the luminance Y of a color in a given RGB color space:

```c++
namespace RGB
{    
    float RGBToLuminance(const Math::Vector3f& linearRGB, const Math::Matrix3f& RGBToXYZ);
    
    Math::Vector3f GetLuminanceWeights(const Math::Matrix3f& RGBToXYZ);
}
```

### White point namespaces

All white points available are described in a dedicated namespace that follows the structure bellow:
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

### White point Chromatic Adaptation

A Chromatic Adaptation Matrix can be built from the following function:  

```c++
enum EChromaticAdaptationMethod : uint8_t
{
    CAM_XYZScaling = 0,
    CAM_VonKries,
    CAM_Bardford
};
Math::Matrix3f CalculateWhitePointChangeMatrix( Math::Vector2f chromaWhiteSrc, Math::Vector2f chromaWhiteDst, EChromaticAdaptationMethod method = CAM_Bardford );
```

### Gamut namespaces

All RGB color space Gamuts available are described in a dedicated namespace that follows the structure bellow:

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


An enum represent each possible color space a 3 component value can represent.
```c++
enum EColorSpace : uint8_t
{
    CS_Rec709,

    CS_DciP3D65, // DCI-P3 with white point at D65
    
    CS_Rec2020,

    CS_ArriLogC, // Alexa wide gamut
    
    CS_XYZ, // CIE XYZ color space
    
    CS_xyY, // CIE xy chromatic space + Y as brightness
};
```

## Signal encoding

All Signal Encoding are described in a dedicated namespace that follows the structure bellow: 
```c++
namespace SomeSignalEncoding
{
    float OETF(float linear);
    float OETF(float linear, /*Parameters*/ ...); // if existing
    float EOTF(float PQ);
    float EOTF(float PQ, /*Parameters*/ ...); // if existing
    
    double OETF(double linear);
    double OETF(double linear, /*Parameters*/ ...); // if existing
    double EOTF(double PQ);
    double EOTF(double PQ, /*Parameters*/ ...); // if existing
}
```
They essentially exposes a Opto-Electronic Transfer Function (OETF) and Electro-Optical Transfer Function (EOTF) to encode and decode a light signal.

Signal Encoding are:
| Encoding    | namespace  | specification      |
| ----------- | ---------- | ------------------ |
| sRGB        | ```sRGB``` | IEC 61966-2-1:1999 |
| PQ          | ```PQ```   | SMPTE ST 2084      |

An enum represent each possible encoding a signal can have.
```c++
enum EColorSpace : uint8_t
{
    SE_Unencoded = 0,  // Raw Data (like linear but not normalized)
    
    SE_Linear, // Linear Data

    SE_ArriLogC, // LogC

    SE_sRGB, // sRGB monitor encoding

    SE_PQ,  // PQ curve
};
```

## Spectral Rendering

Under the ```Spectral```, there is the CIE Second Observer curve to go from wavelengh to XYZ signal.

```c++
namespace Spectral
{
    constexpr size_t WavelenghMin = 360;
    constexpr size_t WavelenghMax = 830;
    constexpr size_t WavelenghSampleStep = 1;

    // CIE Second observer from WavelenghMin (360nm) to WavelenghMax (830nm, included) with a sampling step of WavelenghSampleStep (1nm)
    extern const std::array<Math::Vector3f, /*...*/> CIE_SecondObserver;

    // Given a wavelength, return XYZ color
    Math::Vector3f WavelengthToXYZ(float wavelength);
}
```