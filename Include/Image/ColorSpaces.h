#pragma once

#include <cstdint>
#include <array>

#include "Shared/Annotations.h"
#include "Math/RMath.h"

enum EColorSpace : uint8_t
{
    CS_Rec709 = 0,

    // DCI-P3 with white point at D65
    CS_DciP3D65,
    
    CS_Rec2020,

    // Alexa wide gamut
    CS_ArriLogC,
    
    CS_XYZ,
    
    CS_xyY,
    
    // TODO
    // CS_YUV,
    // CS_YCbCr_Rec709,

    CS_Count
};

enum ESignalEncodingType : uint8_t
{
    // Raw Data (like linear but not normalized)
    SE_Unencoded = 0, 
    
    // Linear Data
    SE_Linear,

    // LogC
    SE_ArriLogC,

    // sRGB monitor encoding
    SE_sRGB,

    // PQ curve
    SE_PQ,
    
    // TODO
    // G_BT1886,
    // G_Gamma_2_6,

    SE_Count
};

Math::Matrix3f CalculateRGBtoXYZMatrix( Math::Vector2f chromaRed, Math::Vector2f chromaGreen, Math::Vector2f chromaBlue, Math::Vector2f chromaWhite = /*D65*/ Math::Vector2f( 0.31270f, 0.32900f ), float YLuma = 1.0 );

enum EChromaticAdaptationMethod : uint8_t
{
    CAM_XYZScaling = 0,
    CAM_VonKries,
    CAM_Bardford
};
Math::Matrix3f CalculateWhitePointChangeMatrix( Math::Vector2f chromaWhiteSrc, Math::Vector2f chromaWhiteDst, EChromaticAdaptationMethod method = CAM_Bardford );

namespace RGB
{    
    INLINE float RGBToLuminance(const Math::Vector3f& linearRGB, const Math::Matrix3f& RGBToXYZ)
    {
        Math::Vector3f XYZ = RGBToXYZ * linearRGB;
        return XYZ.y;
    }
    
    INLINE Math::Vector3f GetLuminanceWeights(const Math::Matrix3f& RGBToXYZ)
    {
        return Math::Vector3f(RGBToXYZ(1, 0), RGBToXYZ(1, 1), RGBToXYZ(1, 2));
    }
}

namespace XYZ
{
    INLINE Math::Vector3f ToxyY(const Math::Vector3f& XYZ, const Math::Vector2f& whitePoint)
    {
        const float sum = XYZ.x + XYZ.y + XYZ.z;
        if (sum > 1e-8f)
        {
            return Math::Vector3f(
                XYZ.x / sum,
                XYZ.y / sum,
                XYZ.y
            );
        }
        
        // Fallback (pure black) is white point with 0 as luminance
        return Math::Vector3f(whitePoint.x, whitePoint.y, 0.0f);
    }
    
    INLINE Math::Vector3d ToxyY(const Math::Vector3d& XYZ, const Math::Vector2d& whitePoint)
    {
        const float sum = XYZ.x + XYZ.y + XYZ.z;
        if (sum > 1e-8f)
        {
            return Math::Vector3d(
                XYZ.x / sum,
                XYZ.y / sum,
                XYZ.y
            );
        }
        
        // Fallback (pure black) is white point with 0 as luminance
        return Math::Vector3d(whitePoint.x, whitePoint.y, 0.0f);
    }
}

// x,y are chromaticity, Y is luminance
namespace xyY
{
    INLINE Math::Vector3f ToXYZ(const Math::Vector3f& xyY)
    {
        const float x = xyY.x;
        const float y = xyY.y;
        const float Y = xyY.z;
        if (y > 1e-8f && Y > 0.0f)
        {
            return Math::Vector3f(
                (x / y) * Y,
                Y,
                ((1.0f - x - y) / y) * Y
            );
        }
        return Math::Vector3f(0.0f, 0.0f, 0.0f);
    }
    INLINE Math::Vector3d ToXYZ(const Math::Vector3d& xyY)
    {
        const double x = xyY.x;
        const double y = xyY.y;
        const double Y = xyY.z;
        if (y > 1e-12 && Y > 0.0)
        {
            return Math::Vector3d(
                (x / y) * Y,
                Y,
                ((1.0 - x - y) / y) * Y
            );
        }
        return Math::Vector3d(0.0, 0.0, 0.0);
    }
    
    INLINE Math::Vector3f ToXYZ(const Math::Vector2f& xy, float Y)
    {
        return ToXYZ(Math::Vector3f(xy.x, xy.y, Y));
    }
    
    INLINE Math::Vector3d ToXYZ(const Math::Vector2d& xy, double Y)
    {
        return ToXYZ(Math::Vector3d(xy.x, xy.y, Y));
    }
}

namespace D65
{
    INLINE Math::Vector2f WhitePoint()    {return Math::Vector2f(0.31270f, 0.32900f);}
}

namespace Rec709
{
    INLINE Math::Vector2f WhitePoint()    {return D65::WhitePoint();}
    INLINE Math::Vector2f Red()           {return Math::Vector2f(0.64f, 0.33f);}
    INLINE Math::Vector2f Green()         {return Math::Vector2f(0.30f, 0.60f);}
    INLINE Math::Vector2f Blue()          {return Math::Vector2f(0.15f, 0.06f);}

    // https://en.wikipedia.org/wiki/Rec._709
    INLINE Math::Matrix3f ToXYZ() 
    { 
        return CalculateRGBtoXYZMatrix( Red(), Green(), Blue(), WhitePoint());
    }

    INLINE Math::Matrix3f FromXYZ() { return Inverse(ToXYZ()); }
}

namespace sRGB
{
    float OETF(float linear);
    float OETF(float linear, float gamma, float alpha);
    float EOTF(float sRGB);
    float EOTF(float sRGB, float gamma, float alpha);
    
    double OETF(double linear);
    double OETF(double linear, double gamma, double alpha);
    double EOTF(double sRGB);
    double EOTF(double sRGB, double gamma, double alpha);
}

namespace PQ
{
    float OETF(float linear);
    float EOTF(float PQ);
    
    double OETF(double linear);
    double EOTF(double PQ);
}


namespace DciP3D65
{
    INLINE Math::Vector2f WhitePoint()    {return D65::WhitePoint();}
    INLINE Math::Vector2f Red()           {return Math::Vector2f(0.680f, 0.320f);}
    INLINE Math::Vector2f Green()         {return Math::Vector2f(0.265f, 0.690f);}
    INLINE Math::Vector2f Blue()          {return Math::Vector2f(0.150f, 0.060f);}

    // https://en.wikipedia.org/wiki/DCI-P3
    INLINE Math::Matrix3f ToXYZ() 
    { 
        return CalculateRGBtoXYZMatrix( Red(), Green(), Blue(), WhitePoint());
    }

    INLINE Math::Matrix3f FromXYZ() { return Inverse(ToXYZ()); }
}

namespace Rec2020
{
    INLINE Math::Vector2f WhitePoint()    {return D65::WhitePoint();}
    INLINE Math::Vector2f Red()           {return Math::Vector2f(0.708f, 0.292f);}
    INLINE Math::Vector2f Green()         {return Math::Vector2f(0.170f, 0.797f);}
    INLINE Math::Vector2f Blue()          {return Math::Vector2f(0.131f, 0.046f);}

    // https://en.wikipedia.org/wiki/Rec._2020
    INLINE Math::Matrix3f ToXYZ() 
    { 
        return CalculateRGBtoXYZMatrix( Red(), Green(), Blue(), WhitePoint());
    }

    INLINE Math::Matrix3f FromXYZ() { return Inverse(ToXYZ()); }
}

namespace Rec2100
{
    INLINE Math::Vector2f WhitePoint()    {return Rec2020::WhitePoint();}
    INLINE Math::Vector2f Red()           {return Rec2020::Red();}
    INLINE Math::Vector2f Green()         {return Rec2020::Green();}
    INLINE Math::Vector2f Blue()          {return Rec2020::Blue();}

    // https://en.wikipedia.org/wiki/Rec._2100
    INLINE Math::Matrix3f ToXYZ()   { return Rec2020::ToXYZ(); };
    INLINE Math::Matrix3f FromXYZ() { return Rec2020::FromXYZ(); };
}

namespace ArriLogC
{
    INLINE Math::Vector2f WhitePoint()    {return D65::WhitePoint();}
    INLINE Math::Vector2f Red()           {return Math::Vector2f(0.6840f, 0.3130f);}
    INLINE Math::Vector2f Green()         {return Math::Vector2f(0.2210f, 0.8480f);}
    INLINE Math::Vector2f Blue()          {return Math::Vector2f(0.0861f, -0.1020f);}

    const Math::Matrix3f CSArriLogCToCSXYZMat
    {
        // Check Row/Column major
        0.638008f, 0.214704f, 0.097744f,
        0.291954f, 0.823841f, -0.115795f,
        0.002798f, -0.067034f, 1.153294f
    };

    const Math::Matrix3f CSXYZToCSArriLogCMat
    {
        // Check Row/Column major
        1.789066f, -0.482534f, -0.200076f,
        -0.639849f, 1.396400f, 0.194432f,
        -0.041532f, 0.082335f, 0.878868f
    };
    
    INLINE Math::Matrix3f ToXYZ() 
    {
        return CSArriLogCToCSXYZMat;
        return CalculateRGBtoXYZMatrix( Red(), Green(), Blue(), WhitePoint());
    }

    INLINE Math::Matrix3f FromXYZ()
    {
        return CSXYZToCSArriLogCMat;
        return Inverse(ToXYZ());
    }

    // http://strattoncamera.com/pdf/11-06-30_Alexa_LogC_Curve.pdf
    struct EI160
    {
        static constexpr double cut = 0.005561;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.080216;
        static constexpr double c = 0.269036;
        static constexpr double d = 0.381991;
        static constexpr double e = 5.842037;
        static constexpr double f = 0.092778;
    };
    struct EI200
    {
        static constexpr double cut = 0.006208;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.076621;
        static constexpr double c = 0.266007;
        static constexpr double d = 0.382478;
        static constexpr double e = 5.776265;
        static constexpr double f = 0.092782;
    };
    struct EI250
    {
        static constexpr double cut = 0.006871;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.072941;
        static constexpr double c = 0.262978;
        static constexpr double d = 0.382966;
        static constexpr double e = 5.710494;
        static constexpr double f = 0.092786;
    };
    struct EI320
    {
        static constexpr double cut = 0.007622;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.068768;
        static constexpr double c = 0.259627;
        static constexpr double d = 0.383508;
        static constexpr double e = 5.637732;
        static constexpr double f = 0.092791;
    };
    struct EI400
    {
        static constexpr double cut = 0.008318;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.064901;
        static constexpr double c = 0.256598;
        static constexpr double d = 0.383999;
        static constexpr double e = 5.571960;
        static constexpr double f = 0.092795;
    };
    struct EI500
    {
        static constexpr double cut = 0.009031;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.060939;
        static constexpr double c = 0.253569;
        static constexpr double d = 0.384493;
        static constexpr double e = 5.506188;
        static constexpr double f = 0.092800;
    };
    struct EI640
    {
        static constexpr double cut = 0.009840;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.056443;
        static constexpr double c = 0.250219;
        static constexpr double d = 0.385040;
        static constexpr double e = 5.433426;
        static constexpr double f = 0.092805;
    };
    struct EI800
    {
        static constexpr double cut = 0.010591;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.052272;
        static constexpr double c = 0.247190;
        static constexpr double d = 0.385537;
        static constexpr double e = 5.367655;
        static constexpr double f = 0.092809;
    };
    struct EI1000
    {
        static constexpr double cut = 0.011361;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.047996;
        static constexpr double c = 0.244161;
        static constexpr double d = 0.386036;
        static constexpr double e = 5.301883;
        static constexpr double f = 0.092814;
    };
    struct EI1280
    {
        static constexpr double cut = 0.012235;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.043137;
        static constexpr double c = 0.240810;
        static constexpr double d = 0.386590;
        static constexpr double e = 5.229121;
        static constexpr double f = 0.092819;
    };
    struct EI1600
    {
        static constexpr double cut = 0.013047;
        static constexpr double a = 5.555556;
        static constexpr double b = 0.038625;
        static constexpr double c = 0.237781;
        static constexpr double d = 0.387093;
        static constexpr double e = 5.163350;
        static constexpr double f = 0.092824;
    };

    template <typename EI = EI800>
    INLINE float OETF(float linear)
    {
        return (linear > EI::cut) ? EI::c * log10(EI::a * linear + EI::b) + EI::d : EI::e * linear + EI::f;
    }

    template <typename EI = EI800>
    INLINE float EOTF(float logC)
    {
        return (logC > (EI::e * EI::cut + EI::f)) ? (pow(10, (logC - EI::d) / EI::c) - 2) / EI::a : (logC - EI::f) / EI::e;
    }
    
    template <typename EI = EI800>
    INLINE double OETF(double linear)
    {
        return (linear > EI::cut) ? EI::c * log10(EI::a * linear + EI::b) + EI::d : EI::e * linear + EI::f;
    }

    template <typename EI = EI800>
    INLINE double EOTF(double logC)
    {
        return (logC > (EI::e * EI::cut + EI::f)) ? (pow(10, (logC - EI::d) / EI::c) - 2) / EI::a : (logC - EI::f) / EI::e;
    }
}

namespace Spectral
{
    constexpr size_t WavelenghMin = 360;
    constexpr size_t WavelenghMax = 830;
    constexpr size_t WavelenghSampleStep = 1;
    constexpr size_t CIE_SecondObserverSampleCount = ((WavelenghMax + 1) - WavelenghMin) / WavelenghSampleStep; 

    // CIE Second observer from WavelenghMin (360nm) to WavelenghMax (830nm, included) with a sampling step of WavelenghSampleStep (1nm)
    extern const std::array<Math::Vector3f, CIE_SecondObserverSampleCount> CIE_SecondObserver;

    // Given a wavelength, return XYZ color
    Math::Vector3f WavelengthToXYZ(float wavelength);
}
