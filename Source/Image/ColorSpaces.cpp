#include "ColorSpaces.h"

Math::Matrix3f CalculateRGBtoXYZMatrix(Math::Vector2f chromaRed, Math::Vector2f chromaGreen, Math::Vector2f chromaBlue, Math::Vector2f chromaWhite, float YLuma)
{
    Math::Vector3f X_r = xyY::ToXYZ(chromaRed, YLuma);
    Math::Vector3f X_g = xyY::ToXYZ(chromaGreen, YLuma);
    Math::Vector3f X_b = xyY::ToXYZ(chromaBlue, YLuma);
    Math::Vector3f W = xyY::ToXYZ(chromaWhite, YLuma);

    // Build matrix M from columns of primaries
    Math::Matrix3f M = {
        X_r[0], X_g[0], X_b[0],
        X_r[1], X_g[1], X_b[1],
        X_r[2], X_g[2], X_b[2]
    };

    // Invert M matrix
    Math::Matrix3f Minv = Inverse(M);

    // Solve for scaling factors: S = Minv * W
    Math::Vector3f S = Minv * W;

    // Scale columns of M by S to get RGB to XYZ
    Math::Matrix3f RGBtoXYZ = M * Math::Matrix3f::Scale(S);

    return RGBtoXYZ;
}

static Math::Matrix3f VonKriesMatrix = Math::Matrix3f
(
    0.40024f,   0.70760f,   -0.08081f,
    -0.22630f,  1.16532f,   0.04570f,
    0,          0,          0.91822f
);

static Math::Matrix3f VonKriesInverseMatrix = Math::Matrix3f
(
    1.85993f,   -1.12381f,  0.219897f,
    0.36119f,   0.63881f,   -0.00006f,
    0,          0,          1.08906f
);

static Math::Matrix3f BardfordMatrix = Math::Matrix3f
(
    0.8951f,    0.2664f,    -0.1614f,
    -0.7502f,   1.7135f,    0.0367f,
    0.0389f,    -0.0685f,   1.0296f
);

static Math::Matrix3f BardfordInverseMatrix = Math::Matrix3f
(
    0.98699f,   -0.14705f,  0.15996f,
    0.43230f,   0.51836f,   0.04929f,
    -0.00852f,  0.04004f,   0.96848f
);

Math::Matrix3f CalculateWhitePointChangeMatrix(Math::Vector2f chromaWhiteSrc, Math::Vector2f chromaWhiteDst, EChromaticAdaptationMethod method)
{    
    const Math::Vector3f src_XYZ = xyY::ToXYZ(Math::Vector3f(chromaWhiteSrc.x, chromaWhiteSrc.y, 1.f));
    const Math::Vector3f dst_XYZ = xyY::ToXYZ(Math::Vector3f(chromaWhiteDst.x, chromaWhiteDst.y, 1.f));
    
    switch (method)
    {
    case CAM_XYZScaling:
        {
            return Math::Matrix3f(
                dst_XYZ.x / src_XYZ.x, 0., 0.,
                0., dst_XYZ.y / src_XYZ.y, 0.,
                0., 0., dst_XYZ.z / src_XYZ.z
            );
        }
        
    case CAM_VonKries:
        {
            const Math::Vector3f src_coneResp = VonKriesMatrix * src_XYZ;
            const Math::Vector3f des_coneResp = VonKriesMatrix * dst_XYZ;
            
            return VonKriesMatrix * Math::Matrix3f(
                des_coneResp.x / src_coneResp.x, 0., 0.,
                0., des_coneResp.y / src_coneResp.y, 0.,
                0., 0., des_coneResp.z / src_coneResp.z
            ) * VonKriesInverseMatrix;
        }
        
    case CAM_Bardford: 
        {
            const Math::Vector3f src_coneResp = BardfordMatrix * src_XYZ;
            const Math::Vector3f des_coneResp = BardfordMatrix * dst_XYZ;
            
            return BardfordMatrix * Math::Matrix3f(
                des_coneResp.x / src_coneResp.x, 0., 0.,
                0., des_coneResp.y / src_coneResp.y, 0.,
                0., 0., des_coneResp.z / src_coneResp.z
            ) * BardfordInverseMatrix;
        }
        
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported Chromatic Adaptation Method")
    }
}

float PQ::OETF(float linear)
{
    // Constants from SMPTE ST 2084-2014
    const float m1 = 0.1593017578125; // = 2610. / 4096. * .25;
    const float m2 = 78.84375; // = 2523. / 4096. *  128;
    const float c1 = 0.8359375; // = 2392. / 4096. * 32 - 2413./4096.*32 + 1;
    const float c2 = 18.8515625; // = 2413. / 4096. * 32;
    const float c3 = 18.6875; // = 2392. / 4096. * 32;
    const float C = 1.0f;

    float L = linear / C;
    float Lm = pow(L, m1);
    float N1 = (c1 + c2 * Lm);
    float N2 = (1.0f + c3 * Lm);
    float N = N1 / N2;
    float P = pow(N, m2);

    return P;
}

float PQ::EOTF(float PQ)
{
    // Constants from SMPTE ST 2084-2014
    const float m1 = 0.1593017578125; // = 2610. / 4096. * .25;
    const float m2 = 78.84375; // = 2523. / 4096. *  128;
    const float c1 = 0.8359375; // = 2392. / 4096. * 32 - 2413./4096.*32 + 1;
    const float c2 = 18.8515625; // = 2413. / 4096. * 32;
    const float c3 = 18.6875; // = 2392. / 4096. * 32;
    const float C = 1.0f;

    float Np = pow(PQ, 1.f / m2);
    float L = Np - c1;
    L = std::max(0.f, L);
    L = L / (c2 - c3 * Np);
    L = pow(L, 1.f / m1);
    float P = L * C;

    return P;
}

double PQ::OETF(double linear)
{
    // Constants from SMPTE ST 2084-2014
    const double m1 = 0.1593017578125; // = 2610. / 4096. * .25;
    const double m2 = 78.84375; // = 2523. / 4096. *  128;
    const double c1 = 0.8359375; // = 2392. / 4096. * 32 - 2413./4096.*32 + 1;
    const double c2 = 18.8515625; // = 2413. / 4096. * 32;
    const double c3 = 18.6875; // = 2392. / 4096. * 32;
    const double C = 1.0f;

    double L = linear / C;
    double Lm = pow(L, m1);
    double N1 = (c1 + c2 * Lm);
    double N2 = (1.0 + c3 * Lm);
    double N = N1 / N2;
    double P = pow(N, m2);

    return P;
}

double PQ::EOTF(double PQ)
{
    // Constants from SMPTE ST 2084-2014
    const float m1 = 0.1593017578125; // = 2610. / 4096. * .25;
    const float m2 = 78.84375; // = 2523. / 4096. *  128;
    const float c1 = 0.8359375; // = 2392. / 4096. * 32 - 2413./4096.*32 + 1;
    const float c2 = 18.8515625; // = 2413. / 4096. * 32;
    const float c3 = 18.6875; // = 2392. / 4096. * 32;
    const float C = 1.0f;

    double Np = pow(PQ, 1. / m2);
    double L = Np - c1;
    L = std::max(0., L);
    L = L / (c2 - c3 * Np);
    L = pow(L, 1. / m1);
    double P = L * C;

    return P;
}

float sRGB::OETF(float linear)
{
    constexpr float alpha = 0.055;
    constexpr float gamma = 2.4;
    return linear > 0.0031308f ?
        (1.f + alpha) * pow(linear, 1.f / gamma) - alpha :
        12.95f * linear;
}

float sRGB::OETF(float linear, float gamma, float alpha)
{
    return linear > 0.0031308f ?
        (1.f + alpha) * pow(linear, 1.f / gamma) - alpha :
        12.95f * linear;
}

float sRGB::EOTF(float sRGB)
{
    constexpr float alpha = 0.055;
    constexpr float gamma = 2.4;
    return sRGB > 0.04045f ?
        pow((sRGB + alpha) / (1.f + alpha),  gamma):
        sRGB / 12.92;
}

float sRGB::EOTF(float sRGB, float gamma, float alpha)
{
    return sRGB > 0.04045f ?
        pow((sRGB + alpha) / (1.f + alpha),  gamma):
        sRGB / 12.92;
}

double sRGB::OETF(double linear)
{
    constexpr float alpha = 0.055;
    constexpr float gamma = 2.4;
    return linear > 0.0031308f ?
        (1.f + alpha) * pow(linear, 1.f / gamma) - alpha :
        12.95f * linear;
}

double sRGB::OETF(double linear, double gamma, double alpha)
{
    return linear > 0.0031308f ?
    (1.f + alpha) * pow(linear, 1.f / gamma) - alpha :
    12.95f * linear;
}

double sRGB::EOTF(double sRGB)
{
    constexpr float alpha = 0.055;
    constexpr float gamma = 2.4;
    return sRGB > 0.04045f ?
        pow((sRGB + alpha) / (1.f + alpha),  gamma):
        sRGB / 12.92;
}

double sRGB::EOTF(double sRGB, double gamma, double alpha)
{
    return sRGB > 0.04045f ?
        pow((sRGB + alpha) / (1.f + alpha),  gamma):
        sRGB / 12.92;
}

namespace Spectral
{
    const std::array<Math::Vector3f, CIE_SecondObserverSampleCount> CIE_SecondObserver
    {
        Math::Vector3f(0.17556f,0.00529f,0.81915f),
        Math::Vector3f(0.17548f,0.00529f,0.81923f),
        Math::Vector3f(0.17540f,0.00528f,0.81932f),
        Math::Vector3f(0.17532f,0.00527f,0.81941f),
        Math::Vector3f(0.17524f,0.00526f,0.81950f),
        Math::Vector3f(0.17516f,0.00526f,0.81958f),
        Math::Vector3f(0.17509f,0.00525f,0.81966f),
        Math::Vector3f(0.17501f,0.00524f,0.81975f),
        Math::Vector3f(0.17494f,0.00523f,0.81983f),
        Math::Vector3f(0.17488f,0.00522f,0.81990f),
        Math::Vector3f(0.17482f,0.00522f,0.81996f),
        Math::Vector3f(0.17477f,0.00523f,0.82000f),
        Math::Vector3f(0.17472f,0.00524f,0.82004f),
        Math::Vector3f(0.17466f,0.00524f,0.82010f),
        Math::Vector3f(0.17459f,0.00522f,0.82019f),
        Math::Vector3f(0.17451f,0.00518f,0.82031f),
        Math::Vector3f(0.17441f,0.00513f,0.82046f),
        Math::Vector3f(0.17431f,0.00507f,0.82062f),
        Math::Vector3f(0.17422f,0.00502f,0.82076f),
        Math::Vector3f(0.17416f,0.00498f,0.82086f),
        Math::Vector3f(0.17411f,0.00496f,0.82093f),
        Math::Vector3f(0.17409f,0.00496f,0.82095f),
        Math::Vector3f(0.17407f,0.00497f,0.82096f),
        Math::Vector3f(0.17406f,0.00498f,0.82096f),
        Math::Vector3f(0.17404f,0.00498f,0.82098f),
        Math::Vector3f(0.17401f,0.00498f,0.82101f),
        Math::Vector3f(0.17397f,0.00497f,0.82106f),
        Math::Vector3f(0.17393f,0.00494f,0.82113f),
        Math::Vector3f(0.17389f,0.00493f,0.82118f),
        Math::Vector3f(0.17384f,0.00492f,0.82124f),
        Math::Vector3f(0.17380f,0.00492f,0.82128f),
        Math::Vector3f(0.17376f,0.00492f,0.82132f),
        Math::Vector3f(0.17370f,0.00494f,0.82136f),
        Math::Vector3f(0.17366f,0.00494f,0.82140f),
        Math::Vector3f(0.17361f,0.00494f,0.82145f),
        Math::Vector3f(0.17356f,0.00492f,0.82152f),
        Math::Vector3f(0.17351f,0.00490f,0.82159f),
        Math::Vector3f(0.17347f,0.00486f,0.82167f),
        Math::Vector3f(0.17342f,0.00484f,0.82174f),
        Math::Vector3f(0.17338f,0.00481f,0.82181f),
        Math::Vector3f(0.17334f,0.00480f,0.82186f),
        Math::Vector3f(0.17329f,0.00479f,0.82192f),
        Math::Vector3f(0.17324f,0.00478f,0.82198f),
        Math::Vector3f(0.17317f,0.00478f,0.82205f),
        Math::Vector3f(0.17310f,0.00477f,0.82213f),
        Math::Vector3f(0.17302f,0.00478f,0.82220f),
        Math::Vector3f(0.17293f,0.00478f,0.82229f),
        Math::Vector3f(0.17284f,0.00479f,0.82237f),
        Math::Vector3f(0.17275f,0.00480f,0.82245f),
        Math::Vector3f(0.17266f,0.00480f,0.82254f),
        Math::Vector3f(0.17258f,0.00480f,0.82262f),
        Math::Vector3f(0.17249f,0.00480f,0.82271f),
        Math::Vector3f(0.17239f,0.00480f,0.82281f),
        Math::Vector3f(0.17230f,0.00480f,0.82290f),
        Math::Vector3f(0.17219f,0.00482f,0.82299f),
        Math::Vector3f(0.17209f,0.00483f,0.82308f),
        Math::Vector3f(0.17198f,0.00486f,0.82316f),
        Math::Vector3f(0.17187f,0.00489f,0.82324f),
        Math::Vector3f(0.17174f,0.00494f,0.82332f),
        Math::Vector3f(0.17159f,0.00501f,0.82340f),
        Math::Vector3f(0.17141f,0.00510f,0.82349f),
        Math::Vector3f(0.17121f,0.00521f,0.82358f),
        Math::Vector3f(0.17099f,0.00533f,0.82368f),
        Math::Vector3f(0.17077f,0.00547f,0.82376f),
        Math::Vector3f(0.17054f,0.00562f,0.82384f),
        Math::Vector3f(0.17030f,0.00579f,0.82391f),
        Math::Vector3f(0.17005f,0.00597f,0.82398f),
        Math::Vector3f(0.16978f,0.00618f,0.82404f),
        Math::Vector3f(0.16950f,0.00640f,0.82410f),
        Math::Vector3f(0.16920f,0.00664f,0.82416f),
        Math::Vector3f(0.16888f,0.00690f,0.82422f),
        Math::Vector3f(0.16853f,0.00718f,0.82429f),
        Math::Vector3f(0.16815f,0.00749f,0.82436f),
        Math::Vector3f(0.16775f,0.00782f,0.82443f),
        Math::Vector3f(0.16733f,0.00817f,0.82450f),
        Math::Vector3f(0.16690f,0.00855f,0.82455f),
        Math::Vector3f(0.16645f,0.00896f,0.82459f),
        Math::Vector3f(0.16598f,0.00940f,0.82462f),
        Math::Vector3f(0.16548f,0.00987f,0.82465f),
        Math::Vector3f(0.16496f,0.01035f,0.82469f),
        Math::Vector3f(0.16441f,0.01086f,0.82473f),
        Math::Vector3f(0.16383f,0.01138f,0.82479f),
        Math::Vector3f(0.16321f,0.01194f,0.82485f),
        Math::Vector3f(0.16255f,0.01252f,0.82493f),
        Math::Vector3f(0.16185f,0.01314f,0.82501f),
        Math::Vector3f(0.16111f,0.01379f,0.82510f),
        Math::Vector3f(0.16031f,0.01449f,0.82520f),
        Math::Vector3f(0.15947f,0.01523f,0.82530f),
        Math::Vector3f(0.15857f,0.01602f,0.82541f),
        Math::Vector3f(0.15763f,0.01684f,0.82553f),
        Math::Vector3f(0.15664f,0.01771f,0.82565f),
        Math::Vector3f(0.15560f,0.01861f,0.82579f),
        Math::Vector3f(0.15452f,0.01956f,0.82592f),
        Math::Vector3f(0.15340f,0.02055f,0.82605f),
        Math::Vector3f(0.15222f,0.02161f,0.82617f),
        Math::Vector3f(0.15099f,0.02274f,0.82627f),
        Math::Vector3f(0.14969f,0.02395f,0.82636f),
        Math::Vector3f(0.14834f,0.02525f,0.82641f),
        Math::Vector3f(0.14693f,0.02663f,0.82644f),
        Math::Vector3f(0.14547f,0.02812f,0.82641f),
        Math::Vector3f(0.14396f,0.02970f,0.82634f),
        Math::Vector3f(0.14241f,0.03139f,0.82620f),
        Math::Vector3f(0.14080f,0.03321f,0.82599f),
        Math::Vector3f(0.13912f,0.03520f,0.82568f),
        Math::Vector3f(0.13737f,0.03740f,0.82523f),
        Math::Vector3f(0.13550f,0.03988f,0.82462f),
        Math::Vector3f(0.13351f,0.04269f,0.82380f),
        Math::Vector3f(0.13137f,0.04588f,0.82275f),
        Math::Vector3f(0.12909f,0.04945f,0.82146f),
        Math::Vector3f(0.12666f,0.05343f,0.81991f),
        Math::Vector3f(0.12412f,0.05780f,0.81808f),
        Math::Vector3f(0.12147f,0.06259f,0.81594f),
        Math::Vector3f(0.11870f,0.06783f,0.81347f),
        Math::Vector3f(0.11581f,0.07358f,0.81061f),
        Math::Vector3f(0.11278f,0.07989f,0.80733f),
        Math::Vector3f(0.10960f,0.08684f,0.80356f),
        Math::Vector3f(0.10626f,0.09449f,0.79925f),
        Math::Vector3f(0.10278f,0.10286f,0.79436f),
        Math::Vector3f(0.09913f,0.11201f,0.78886f),
        Math::Vector3f(0.09531f,0.12194f,0.78275f),
        Math::Vector3f(0.09129f,0.13270f,0.77601f),
        Math::Vector3f(0.08708f,0.14432f,0.76860f),
        Math::Vector3f(0.08268f,0.15687f,0.76045f),
        Math::Vector3f(0.07812f,0.17042f,0.75146f),
        Math::Vector3f(0.07344f,0.18503f,0.74153f),
        Math::Vector3f(0.06871f,0.20072f,0.73057f),
        Math::Vector3f(0.06399f,0.21747f,0.71854f),
        Math::Vector3f(0.05932f,0.23525f,0.70543f),
        Math::Vector3f(0.05467f,0.25409f,0.69124f),
        Math::Vector3f(0.05003f,0.27400f,0.67597f),
        Math::Vector3f(0.04539f,0.29498f,0.65963f),
        Math::Vector3f(0.04076f,0.31698f,0.64226f),
        Math::Vector3f(0.03620f,0.33990f,0.62390f),
        Math::Vector3f(0.03176f,0.36360f,0.60464f),
        Math::Vector3f(0.02749f,0.38792f,0.58459f),
        Math::Vector3f(0.02346f,0.41270f,0.56384f),
        Math::Vector3f(0.01970f,0.43776f,0.54254f),
        Math::Vector3f(0.01627f,0.46295f,0.52078f),
        Math::Vector3f(0.01318f,0.48821f,0.49861f),
        Math::Vector3f(0.01048f,0.51340f,0.47612f),
        Math::Vector3f(0.00817f,0.53842f,0.45341f),
        Math::Vector3f(0.00628f,0.56307f,0.43065f),
        Math::Vector3f(0.00487f,0.58712f,0.40801f),
        Math::Vector3f(0.00398f,0.61045f,0.38557f),
        Math::Vector3f(0.00364f,0.63301f,0.36335f),
        Math::Vector3f(0.00386f,0.65482f,0.34132f),
        Math::Vector3f(0.00464f,0.67590f,0.31946f),
        Math::Vector3f(0.00601f,0.69612f,0.29787f),
        Math::Vector3f(0.00799f,0.71534f,0.27667f),
        Math::Vector3f(0.01060f,0.73341f,0.25599f),
        Math::Vector3f(0.01387f,0.75019f,0.23594f),
        Math::Vector3f(0.01777f,0.76561f,0.21662f),
        Math::Vector3f(0.02224f,0.77963f,0.19813f),
        Math::Vector3f(0.02727f,0.79211f,0.18062f),
        Math::Vector3f(0.03282f,0.80293f,0.16425f),
        Math::Vector3f(0.03885f,0.81202f,0.14913f),
        Math::Vector3f(0.04533f,0.81939f,0.13528f),
        Math::Vector3f(0.05218f,0.82516f,0.12266f),
        Math::Vector3f(0.05932f,0.82943f,0.11125f),
        Math::Vector3f(0.06672f,0.83227f,0.10101f),
        Math::Vector3f(0.07430f,0.83380f,0.09190f),
        Math::Vector3f(0.08205f,0.83409f,0.08386f),
        Math::Vector3f(0.08994f,0.83329f,0.07677f),
        Math::Vector3f(0.09794f,0.83159f,0.07047f),
        Math::Vector3f(0.10602f,0.82918f,0.06480f),
        Math::Vector3f(0.11416f,0.82621f,0.05963f),
        Math::Vector3f(0.12235f,0.82277f,0.05488f),
        Math::Vector3f(0.13055f,0.81893f,0.05052f),
        Math::Vector3f(0.13870f,0.81478f,0.04652f),
        Math::Vector3f(0.14677f,0.81040f,0.04283f),
        Math::Vector3f(0.15472f,0.80586f,0.03942f),
        Math::Vector3f(0.16253f,0.80124f,0.03623f),
        Math::Vector3f(0.17024f,0.79652f,0.03324f),
        Math::Vector3f(0.17785f,0.79169f,0.03046f),
        Math::Vector3f(0.18539f,0.78673f,0.02788f),
        Math::Vector3f(0.19288f,0.78163f,0.02549f),
        Math::Vector3f(0.20031f,0.77640f,0.02329f),
        Math::Vector3f(0.20769f,0.77105f,0.02126f),
        Math::Vector3f(0.21503f,0.76559f,0.01938f),
        Math::Vector3f(0.22234f,0.76002f,0.01764f),
        Math::Vector3f(0.22962f,0.75433f,0.01605f),
        Math::Vector3f(0.23689f,0.74852f,0.01459f),
        Math::Vector3f(0.24413f,0.74262f,0.01325f),
        Math::Vector3f(0.25136f,0.73661f,0.01203f),
        Math::Vector3f(0.25858f,0.73051f,0.01091f),
        Math::Vector3f(0.26578f,0.72432f,0.00990f),
        Math::Vector3f(0.27296f,0.71806f,0.00898f),
        Math::Vector3f(0.28013f,0.71172f,0.00815f),
        Math::Vector3f(0.28729f,0.70532f,0.00739f),
        Math::Vector3f(0.29445f,0.69884f,0.00671f),
        Math::Vector3f(0.30160f,0.69231f,0.00609f),
        Math::Vector3f(0.30876f,0.68571f,0.00553f),
        Math::Vector3f(0.31592f,0.67906f,0.00502f),
        Math::Vector3f(0.32306f,0.67237f,0.00457f),
        Math::Vector3f(0.33021f,0.66563f,0.00416f),
        Math::Vector3f(0.33736f,0.65885f,0.00379f),
        Math::Vector3f(0.34451f,0.65203f,0.00346f),
        Math::Vector3f(0.35167f,0.64517f,0.00316f),
        Math::Vector3f(0.35881f,0.63829f,0.00290f),
        Math::Vector3f(0.36596f,0.63138f,0.00266f),
        Math::Vector3f(0.37310f,0.62445f,0.00245f),
        Math::Vector3f(0.38024f,0.61750f,0.00226f),
        Math::Vector3f(0.38738f,0.61054f,0.00208f),
        Math::Vector3f(0.39451f,0.60357f,0.00192f),
        Math::Vector3f(0.40163f,0.59659f,0.00178f),
        Math::Vector3f(0.40873f,0.58961f,0.00166f),
        Math::Vector3f(0.41583f,0.58262f,0.00155f),
        Math::Vector3f(0.42292f,0.57563f,0.00145f),
        Math::Vector3f(0.42999f,0.56865f,0.00136f),
        Math::Vector3f(0.43704f,0.56167f,0.00129f),
        Math::Vector3f(0.44406f,0.55472f,0.00122f),
        Math::Vector3f(0.45106f,0.54777f,0.00117f),
        Math::Vector3f(0.45804f,0.54084f,0.00112f),
        Math::Vector3f(0.46499f,0.53393f,0.00108f),
        Math::Vector3f(0.47190f,0.52705f,0.00105f),
        Math::Vector3f(0.47878f,0.52020f,0.00102f),
        Math::Vector3f(0.48561f,0.51339f,0.00100f),
        Math::Vector3f(0.49241f,0.50661f,0.00098f),
        Math::Vector3f(0.49915f,0.49989f,0.00096f),
        Math::Vector3f(0.50585f,0.49321f,0.00094f),
        Math::Vector3f(0.51249f,0.48659f,0.00092f),
        Math::Vector3f(0.51907f,0.48003f,0.00090f),
        Math::Vector3f(0.52560f,0.47353f,0.00087f),
        Math::Vector3f(0.53207f,0.46709f,0.00084f),
        Math::Vector3f(0.53846f,0.46073f,0.00081f),
        Math::Vector3f(0.54479f,0.45443f,0.00078f),
        Math::Vector3f(0.55103f,0.44823f,0.00074f),
        Math::Vector3f(0.55719f,0.44210f,0.00071f),
        Math::Vector3f(0.56327f,0.43606f,0.00067f),
        Math::Vector3f(0.56926f,0.43010f,0.00064f),
        Math::Vector3f(0.57515f,0.42423f,0.00062f),
        Math::Vector3f(0.58094f,0.41846f,0.00060f),
        Math::Vector3f(0.58665f,0.41276f,0.00059f),
        Math::Vector3f(0.59222f,0.40719f,0.00059f),
        Math::Vector3f(0.59766f,0.40176f,0.00058f),
        Math::Vector3f(0.60293f,0.39650f,0.00057f),
        Math::Vector3f(0.60803f,0.39141f,0.00056f),
        Math::Vector3f(0.61298f,0.38648f,0.00054f),
        Math::Vector3f(0.61778f,0.38171f,0.00051f),
        Math::Vector3f(0.62246f,0.37705f,0.00049f),
        Math::Vector3f(0.62704f,0.37249f,0.00047f),
        Math::Vector3f(0.63152f,0.36803f,0.00045f),
        Math::Vector3f(0.63590f,0.36367f,0.00043f),
        Math::Vector3f(0.64016f,0.35943f,0.00041f),
        Math::Vector3f(0.64427f,0.35533f,0.00040f),
        Math::Vector3f(0.64823f,0.35140f,0.00037f),
        Math::Vector3f(0.65203f,0.34763f,0.00034f),
        Math::Vector3f(0.65567f,0.34402f,0.00031f),
        Math::Vector3f(0.65917f,0.34055f,0.00028f),
        Math::Vector3f(0.66253f,0.33722f,0.00025f),
        Math::Vector3f(0.66576f,0.33401f,0.00023f),
        Math::Vector3f(0.66887f,0.33092f,0.00021f),
        Math::Vector3f(0.67186f,0.32795f,0.00019f),
        Math::Vector3f(0.67472f,0.32509f,0.00019f),
        Math::Vector3f(0.67746f,0.32236f,0.00018f),
        Math::Vector3f(0.68008f,0.31975f,0.00017f),
        Math::Vector3f(0.68258f,0.31725f,0.00017f),
        Math::Vector3f(0.68497f,0.31486f,0.00017f),
        Math::Vector3f(0.68725f,0.31259f,0.00016f),
        Math::Vector3f(0.68943f,0.31041f,0.00016f),
        Math::Vector3f(0.69151f,0.30834f,0.00015f),
        Math::Vector3f(0.69349f,0.30637f,0.00014f),
        Math::Vector3f(0.69539f,0.30448f,0.00013f),
        Math::Vector3f(0.69721f,0.30267f,0.00012f),
        Math::Vector3f(0.69894f,0.30095f,0.00011f),
        Math::Vector3f(0.70061f,0.29930f,0.00009f),
        Math::Vector3f(0.70219f,0.29773f,0.00008f),
        Math::Vector3f(0.70371f,0.29622f,0.00007f),
        Math::Vector3f(0.70516f,0.29477f,0.00007f),
        Math::Vector3f(0.70656f,0.29338f,0.00006f),
        Math::Vector3f(0.70792f,0.29203f,0.00005f),
        Math::Vector3f(0.70923f,0.29072f,0.00005f),
        Math::Vector3f(0.71050f,0.28945f,0.00005f),
        Math::Vector3f(0.71173f,0.28823f,0.00004f),
        Math::Vector3f(0.71290f,0.28706f,0.00004f),
        Math::Vector3f(0.71403f,0.28593f,0.00004f),
        Math::Vector3f(0.71512f,0.28484f,0.00004f),
        Math::Vector3f(0.71616f,0.28380f,0.00004f),
        Math::Vector3f(0.71716f,0.28281f,0.00003f),
        Math::Vector3f(0.71812f,0.28185f,0.00003f),
        Math::Vector3f(0.71903f,0.28094f,0.00003f),
        Math::Vector3f(0.71991f,0.28006f,0.00003f),
        Math::Vector3f(0.72075f,0.27922f,0.00003f),
        Math::Vector3f(0.72155f,0.27842f,0.00003f),
        Math::Vector3f(0.72232f,0.27766f,0.00002f),
        Math::Vector3f(0.72303f,0.27695f,0.00002f),
        Math::Vector3f(0.72370f,0.27628f,0.00002f),
        Math::Vector3f(0.72433f,0.27566f,0.00001f),
        Math::Vector3f(0.72491f,0.27508f,0.00001f),
        Math::Vector3f(0.72547f,0.27453f,0.00000f),
        Math::Vector3f(0.72599f,0.27401f,0.00000f),
        Math::Vector3f(0.72649f,0.27351f,0.00000f),
        Math::Vector3f(0.72698f,0.27302f,0.00000f),
        Math::Vector3f(0.72743f,0.27257f,0.00000f),
        Math::Vector3f(0.72786f,0.27214f,0.00000f),
        Math::Vector3f(0.72827f,0.27173f,0.00000f),
        Math::Vector3f(0.72866f,0.27134f,0.00000f),
        Math::Vector3f(0.72902f,0.27098f,0.00000f),
        Math::Vector3f(0.72936f,0.27064f,0.00000f),
        Math::Vector3f(0.72968f,0.27032f,0.00000f),
        Math::Vector3f(0.72997f,0.27003f,0.00000f),
        Math::Vector3f(0.73023f,0.26977f,0.00000f),
        Math::Vector3f(0.73047f,0.26953f,0.00000f),
        Math::Vector3f(0.73069f,0.26931f,0.00000f),
        Math::Vector3f(0.73090f,0.26910f,0.00000f),
        Math::Vector3f(0.73109f,0.26891f,0.00000f),
        Math::Vector3f(0.73128f,0.26872f,0.00000f),
        Math::Vector3f(0.73147f,0.26853f,0.00000f),
        Math::Vector3f(0.73165f,0.26835f,0.00000f),
        Math::Vector3f(0.73183f,0.26817f,0.00000f),
        Math::Vector3f(0.73199f,0.26801f,0.00000f),
        Math::Vector3f(0.73215f,0.26785f,0.00000f),
        Math::Vector3f(0.73230f,0.26770f,0.00000f),
        Math::Vector3f(0.73244f,0.26756f,0.00000f),
        Math::Vector3f(0.73258f,0.26742f,0.00000f),
        Math::Vector3f(0.73272f,0.26728f,0.00000f),
        Math::Vector3f(0.73286f,0.26714f,0.00000f),
        Math::Vector3f(0.73300f,0.26700f,0.00000f),
        Math::Vector3f(0.73314f,0.26686f,0.00000f),
        Math::Vector3f(0.73328f,0.26672f,0.00000f),
        Math::Vector3f(0.73342f,0.26658f,0.00000f),
        Math::Vector3f(0.73355f,0.26645f,0.00000f),
        Math::Vector3f(0.73368f,0.26632f,0.00000f),
        Math::Vector3f(0.73381f,0.26619f,0.00000f),
        Math::Vector3f(0.73394f,0.26606f,0.00000f),
        Math::Vector3f(0.73405f,0.26595f,0.00000f),
        Math::Vector3f(0.73414f,0.26586f,0.00000f),
        Math::Vector3f(0.73422f,0.26578f,0.00000f),
        Math::Vector3f(0.73429f,0.26571f,0.00000f),
        Math::Vector3f(0.73434f,0.26566f,0.00000f),
        Math::Vector3f(0.73439f,0.26561f,0.00000f),
        Math::Vector3f(0.73444f,0.26556f,0.00000f),
        Math::Vector3f(0.73448f,0.26552f,0.00000f),
        Math::Vector3f(0.73452f,0.26548f,0.00000f),
        Math::Vector3f(0.73456f,0.26544f,0.00000f),
        Math::Vector3f(0.73459f,0.26541f,0.00000f),
        Math::Vector3f(0.73462f,0.26538f,0.00000f),
        Math::Vector3f(0.73465f,0.26535f,0.00000f),
        Math::Vector3f(0.73467f,0.26533f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f),
        Math::Vector3f(0.73469f,0.26531f,0.00000f)
    };

    Math::Vector3f WavelengthToXYZ(float wavelength)
    {    
        // Clamp wavelength to visible range
        wavelength = Math::Clamp(wavelength, static_cast<float>(WavelenghMin), static_cast<float>(WavelenghMin));

        float waveBoundMin = std::trunc(wavelength);
        float waveBoundMax = waveBoundMin + 1;
        float t = Math::InverseLerp(waveBoundMin, waveBoundMax, wavelength);
        
        return Math::LinearInterpolate(CIE_SecondObserver[size_t(waveBoundMin)], CIE_SecondObserver[size_t(waveBoundMax)], t);
    }
}