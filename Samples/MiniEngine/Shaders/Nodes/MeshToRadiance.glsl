#version 430

// Pipeline matrix enums
#define SKYLIGHT_CUBE_MAP 0
#define SKYLIGHT_HDRI 1
#define GLTF_MATERIAL_PARAMS_UNIFORMS 0
#define GLTF_MATERIAL_PARAMS_UNIFORM_BUFFER 1
#define GLTF_MATERIAL_OPAQUE 0
#define GLTF_MATERIAL_MASKED 1
#define GLTF_MATERIAL_TRANSPARENT 2
#define DRAWCALL_REGULAR 0
#define DRAWCALL_MULTIDRAW_ARRAYS 1
#define DRAWCALL_MULTIDRAW_ELEMENTS 2

// Scene cameras
#include "Include/Camera.glsl"

layout(binding = 0, std430) readonly buffer CurrentCameras
{
    CameraData cameras[];
};

layout(binding = 1, std430) readonly buffer PreviousCameras
{
    CameraData prevCameras[];
};


#ifdef VERTEX_SHADER
layout(location= 0) in vec3 position;
layout(location= 1) in vec3 normal;
layout(location= 2) in vec2 coordinates;

// TODO GLTF import to GPU does not provide tangents necessarly, needs fixing
// layout(location= 2) in vec3 tangent;
// layout(location= 3) in vec2 coordinates;

layout(location= 0) out vec3 FragWorldPosition;
layout(location= 1) out vec3 FragNormal;
// layout(location= 2) out vec3 FragTangent;
// layout(location= 3) out vec3 FragBiTangent;
layout(location= 2) out vec2 UV0;
layout(location= 3) out mat3 FragTBN;

uniform mat4 Model, InverseModel;

vec4 M(vec4 position)
{
    return Model * position;
}

vec4 InverseM(vec4 position)
{
    return position * InverseModel;
}

vec3 gramSchmidt(vec3 T, vec3 N)
{
    return normalize(T - dot(T, N) * N);
}

void main( )
{
    gl_Position = WorldToProj(cameras[0], M(vec4(position, 1)));

    vec4 FragWorldPositionH  = M(vec4(position, 1));
    FragWorldPosition = FragWorldPositionH.xyz / FragWorldPositionH.w;

    UV0 = coordinates;

    // TODO GLTF import to GPU does not provide tangents necessarly, needs fixing
    // FragNormal = normalize(vec3(M(vec4(normal,     0.0))));
    // FragTangent = normalize(vec3(M(vec4(tangent,   0.0))));
    // FragTangent = normalize(FragTangent - dot(FragTangent, FragNormal) * FragNormal);
    // FragBiTangent = cross(FragNormal, FragTangent);

    FragNormal = normalize(vec3(M(vec4(normal,     0.0))));

    // ── Tangent derivation ────────────────────────────────────────────────
    // We need a vector that points in the direction of increasing U on the
    // surface. With only per-vertex data we approximate this by choosing an
    // arbitrary "up" reference that is not parallel to N, then projecting it
    // onto the tangent plane.  We pick between two candidates to avoid the
    // singularity when N is nearly parallel to the candidate.

    // Candidate 1: world +X  (good when N is mostly vertical)
    // Candidate 2: world +Y  (good when N is mostly horizontal)
    // Choosing the one that is most perpendicular to N minimises the
    // initial skew before Gram-Schmidt.
    vec3 refAxis   = (abs(FragNormal.y) < 0.9) ? vec3(0.0, 1.0, 0.0) : vec3(0.0, 0.0, 1.0);

    // Initial tangent: perpendicular to N, aimed along refAxis.
    // This gives a consistent "U direction" over the surface that
    // aligns with typical cylindrical / planar UV layouts.
    vec3 T_raw = gramSchmidt(refAxis, FragNormal);

    // Incorporate the actual UV coordinates so that the tangent tracks the
    // UV seams rather than just the geometry.  We rotate T_raw by the
    // per-vertex UV angle — i.e. bias T toward the dU direction implied by
    // the texCoord.  This is a lightweight approximation; for exact results
    // use dFdx/dFdy in the fragment shader or pre-computed tangents.
    float uvAngle  = atan(coordinates.y, coordinates.x);  // U direction hint
    float cosA     = cos(uvAngle);
    float sinA     = sin(uvAngle);
    vec3  B_raw    = cross(FragNormal, T_raw);  // initial bitangent

    // Rotate T_raw in the tangent plane by uvAngle
    vec3 FragTangent = normalize(cosA * T_raw + sinA * B_raw);
    vec3 FragBiTangent = cross(FragNormal, FragTangent); // always re-derive B from N×T
    FragTBN = mat3(FragTangent, FragBiTangent, FragNormal);
}
#endif // VERTEX_SHADER

#ifdef FRAGMENT_SHADER

#include "Include/Math.glsl"
#include "Include/FresnelSchlick.glsl"
#include "Include/GGX.glsl"
#include "Include/PBRLightingModel.glsl"
#include "Include/GLTF.glsl"

// Skylight method switch
#if SKYLIGHT_METHOD == SKYLIGHT_CUBE_MAP
#include "Skylight/CubemapSkylight.glsl"
#endif // SKYLIGHT_METHOD == SKYLIGHT_CUBE_MAP
#if SKYLIGHT_METHOD == SKYLIGHT_HDRI
#include "Skylight/HDRISkylight.glsl"
#endif // SKYLIGHT_METHOD == SKYLIGHT_HDRI

const mat3 RotationX = mat3(
    1,0,0,
    0,0,-1,
    0,1,0
);

float RadicalInverse_VdC(uint bits)
{
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10; // / 0x100000000
}

vec2 Hammersley(uint i, uint N)
{
    return vec2(float(i)/float(N), RadicalInverse_VdC(i));
}

layout(location= 0) in vec3 FragWorldPosition;
layout(location= 1) in vec3 FragNormal;
// layout(location= 2) in vec3 FragTangent;
// layout(location= 3) in vec3 FragBiTangent;
layout(location= 2) in vec2 UV0;
layout(location= 3) in mat3 FragTBN;

// Globals
uniform uint IndirectLightingSampleCount;

// Material
#if GLTF_MATERIAL_PARAMS_MODE == GLTF_MATERIAL_PARAMS_UNIFORMS
uniform vec4 BaseColor;
uniform vec3 EmissiveColor;
uniform vec3 SpecularColor;
uniform float Roughness;
uniform float Metalness;
uniform uint MaterialFlags;

uniform uint UseColorTexture;
uniform uint UseNormalTexture;
uniform uint UseMRTexture;
uniform uint UseAOTexture;
uniform uint UseSpecularTexture;
uniform uint UseEmissiveTexture;
#endif // GLTF_MATERIAL_PARAMS_MODE == GLTF_MATERIAL_PARAMS_UNIFORMS
#if GLTF_MATERIAL_PARAMS_MODE == GLTF_MATERIAL_PARAMS_UNIFORM_BUFFER
layout (std140) uniform ParamBuffer
{
    GLTFMaterial mat;
};
#endif // GLTF_MATERIAL_PARAMS_MODE == GLTF_MATERIAL_PARAMS_UNIFORMS

uniform sampler2D texColor;
uniform sampler2D texNormal;
uniform sampler2D texMR;
uniform sampler2D texAO;
uniform sampler2D texSpecular;
uniform sampler2D texEmissive;

uniform vec3 LightDirection;
uniform vec3 LightColor;
uniform float LightIntensity;

uniform uint SSRMode;
uniform sampler2D texPreviousRadiance;
uniform float PreviousRadianceMips;
uniform sampler2D texPreviousDepth;
uniform uvec2 ViewportSize;

uniform uint SSAOMode;

uniform uint WriteMotionVectors;

layout(location= 0) out vec4 OutColor;
layout(location= 1) out vec3 OutMotion;

void main()
{
    vec3 PixBaseColor;
    vec3 Specular;
    vec3 Emissive;
    float PixMetalness;
    float PixRoughness;
    float PixAmbiantOcclusion;
    vec3 Normal = FragNormal;
    vec3 LocalNormal = vec3(0,0,1);
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
    float opacity = 1.0f;
#endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
#if GLTF_MATERIAL_PARAMS_MODE == GLTF_MATERIAL_PARAMS_UNIFORMS
    PixBaseColor = BaseColor.xyz;
    Specular = SpecularColor;
    Emissive = EmissiveColor;
    PixMetalness = Metalness;
    PixRoughness = Roughness;
    PixAmbiantOcclusion = 1.f;
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
    opacity = BaseColor.a;
#endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT

    if (UseColorTexture == 1)
    {
        vec4 s = texture(texColor, UV0);
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_MASKED
        if (s.a < 0.5f) discard;
#endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_MASKED
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
        opacity = s.a;
#endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
        PixBaseColor = s.xyz * PixBaseColor;
    }
    if (UseMRTexture == 1)
    {
        vec3 mr = texture(texMR, UV0).xyz;
        PixMetalness = mr.z;
        PixRoughness = mr.y;
    }
    if (UseSpecularTexture == 1)
    {
        vec4 specularSample = texture(texSpecular, UV0);
        Specular = specularSample.xyz * Specular;

        PixRoughness = (MaterialFlags & GLTF_Mat_UseSpecularGlossinessPBRExt) != 0 ? specularSample.w : PixRoughness;
    }
    if (UseEmissiveTexture == 1)
    {
        Emissive = texture(texEmissive, UV0).xyz;
    }
    if (UseAOTexture == 1)
    {
        PixAmbiantOcclusion = texture(texAO, UV0).x;
    }
    if (UseNormalTexture == 1)
    {
        LocalNormal = (texture(texNormal, UV0).xyz * 2.f - 1.f);
        LocalNormal.x *= -1;
        LocalNormal.y *= -1;
        Normal = normalize(FragTBN * LocalNormal);
    }
#elif GLTF_MATERIAL_PARAMS_MODE == GLTF_MATERIAL_PARAMS_UNIFORM_BUFFER
    PixBaseColor = mat.color.xyz;
    Specular = mat.specularColor.xyz;
    Emissive = mat.emissive.xyz;
    PixMetalness = mat.metallic;
    PixRoughness = mat.roughness;
    PixAmbiantOcclusion = 1.f;
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
    opacity = mat.color.a;
#endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
    
    uint MaterialFlags = mat.flags;

    if (HasTexture(mat._colorTexture))
    {
        vec4 s = texture(texColor, UV0);
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_MASKED
        if (s.a < 0.5f) discard;
        #endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_MASKED
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
        opacity = s.a;
#endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
        PixBaseColor = s.xyz * PixBaseColor;
    }
    if (HasTexture(mat._metallicRoughnessTexture))
    {
        vec3 mr = texture(texMR, UV0).xyz;
        PixMetalness = mr.z;
        PixRoughness = mr.y;
    }
    if (HasTexture(mat._specularColorTexture))
    {
        vec4 specularSample = texture(texSpecular, UV0);
        Specular = specularSample.xyz * Specular;

        PixRoughness = (MaterialFlags & GLTF_Mat_UseSpecularGlossinessPBRExt) != 0 ? specularSample.w : PixRoughness;
    }
    if (HasTexture(mat._emissiveTexture))
    {
        Emissive = texture(texEmissive, UV0).xyz;
    }
    if (HasTexture(mat._occlusionTexture))
    {
        PixAmbiantOcclusion = texture(texAO, UV0).x;
    }
    if (HasTexture(mat._normalTexture))
    {
        LocalNormal = (texture(texNormal, UV0).xyz * 2.f - 1.f);
        LocalNormal.x *= -1;
        LocalNormal.y *= -1;
        Normal = normalize(FragTBN * LocalNormal);
    }
#endif

    // Motion
    vec4 CurrentCameraPosition = WorldToProj(cameras[0], vec4(FragWorldPosition, 1.0f)); CurrentCameraPosition /= CurrentCameraPosition.w;
    vec4 PreviousCameraPosition = WorldToProj(prevCameras[0], vec4(FragWorldPosition, 1.0f)); PreviousCameraPosition /= PreviousCameraPosition.w;
    vec3 Motion = PreviousCameraPosition.xyw - CurrentCameraPosition.xyw;
    Motion /= 2.0f; // To UV space
    
    
    // Clamp roughness
    PixRoughness = max(PixRoughness, 0.004);

    // Hit point Material settings
    vec3 DiffuseColor = mix(PixBaseColor, vec3(0), PixMetalness);
    vec3 F0 = mix(vec3(0.04), PixBaseColor, PixMetalness);
    float Alpha = PixRoughness * PixRoughness;
    
    if ((MaterialFlags & GLTF_Mat_UseSpecularGlossinessPBRExt) != 0)
    {
        // Color_diff = diffuse.rgb * (1 - max(specular.x, specular.y, specular.z))
        // F0 = specular
        // alpha = roughness ^ 2
        DiffuseColor = mix(PixBaseColor * (1 - max(Specular.x, max(Specular.y, Specular.z))), vec3(0), PixMetalness);
        F0 = mix(vec3(0.04), Specular, PixMetalness);
        PixRoughness = 1 - PixRoughness;
        PixRoughness = max(PixRoughness, 0.004);
        Alpha = (PixRoughness * PixRoughness);
    }

    vec3 finalColor = vec3(0);
    
    // Emissive
    {
        finalColor += Emissive;
    }

    // Direct lighting
    {
        vec3 n = Normal;
        vec3 v = normalize(CameraWorldPosition(cameras[0]) - FragWorldPosition);
        vec3 l = normalize(-LightDirection);
        vec3 h = normalize(v + l);

        float CosThetaL = dot(n, l);
        float CosThetaV = dot(n, v);

        if(CosThetaV > 0 && CosThetaL > 0)
        {
            float VdotH = dot(h, v);
            vec3 F = Fresnel(VdotH, F0);

            float D = D_GGX_Heitz2014_EQ71(h, n, Alpha);

            float G = G2_Heitz2014_EQ99(h, n, v, l, Alpha);

            float DGNormalized = (D * G) / max(4 * CosThetaL * CosThetaV , 0.0001);

            vec3 ReflectanceDielectrical = fDielectrical(DiffuseColor, DGNormalized, F);
            vec3 ReflectanceMetallic = fMetallic(DGNormalized, F);

            vec3 Reflectance = mix(ReflectanceDielectrical, ReflectanceMetallic, PixMetalness);

            vec3 Light = LightColor * CosThetaL * LightIntensity;

            finalColor += Reflectance * Light;
        }
    }

    // Indirect lighting
    {
        // For now we only do a manual integration
        {
            vec3 LocalTangent = (RotationX * LocalNormal);
            vec3 LocalBiTangent = cross(LocalNormal, LocalTangent);
            mat3 LocalTBN = mat3(LocalTangent, LocalBiTangent, LocalNormal);

            vec3 v = normalize(CameraWorldPosition(cameras[0]) - FragWorldPosition);
            mat3 TBN =  FragTBN * LocalTBN;
            mat3 InvTBN = transpose(TBN);

            vec3 vNormalSpace = InvTBN * v;

            vec3 sum = vec3(0);
            for (uint i = 0u; i < IndirectLightingSampleCount; i++ )
            {
                vec2 u = Hammersley(i, IndirectLightingSampleCount);

                // Ne
                vec3 SampledFace = SampleGGXVNDF_Intel2023(vNormalSpace, Alpha, Alpha, u.x, u.y);

                vec3 n = normalize(TBN * SampledFace);
                vec3 l = reflect(v, n);
                vec3 h = normalize(v + l);

                // PDF D_Ve(Ne) = G1(Ve) * max(0, dot(Ve, Ne)) * D(Ne) / Ve.z
                // float D = D_GGX_Heitz2014_EQ71(h, n, Alpha);
                // float G1 = G1_Heitz2014_EQ98(h, n, v, Alpha);
                // float pdf = G1 * max(0, dot(v, n)) * D / ???; // Ve.z probably not in the right coordinate space, should work better when baking a texture on flat

                float VdotH = dot(h, v);
                vec3 F = Fresnel(VdotH, F0);
                float G1 = G1_Heitz2014_EQ98(h, n, v, Alpha);
                float G2 = G2_Heitz2014_EQ99(h, n, v, l, Alpha);

                vec3 ReflectanceDielectrical = fDielectricalIndirect(DiffuseColor, G2 / G1, F);
                vec3 ReflectanceMetallic = fMetallicIndirect(DiffuseColor, G2 / G1, F);

                vec3 Reflectance = mix(ReflectanceDielectrical, ReflectanceMetallic, PixMetalness);

                // Screen space lighting
                vec3 SkyLight = vec3(0);
                if (SSRMode > 0)
                {
                    float depth = gl_FragCoord.z;

                    bool hit = false;
                    vec3 lView = normalize(WorldToView(cameras[0], l));
                    float PixelDisplacement = length(lView.xy);
                    
                    if (PixelDisplacement > 0.0f)
                    {
                        vec4 pViewSpace = WorldToView(cameras[0], vec4(FragWorldPosition, 1.0f));
                        pViewSpace.xyz /= pViewSpace.w;

                        vec4 pImageSpace = WorldToProj(cameras[0], vec4(FragWorldPosition, 1.0f));
                        pImageSpace.xyz /= pImageSpace.w;
                        pImageSpace.xyz = pImageSpace.xyz / 2.0f + 0.5f; // Projective space to UV space

                        vec3 lUV = ViewToProj(cameras[0], lView);
                        lUV.xyz /= 2.0f; // Projective space to UV space

                        vec3 scaledlUV = lUV * (1 / length(vec2(ViewportSize) / 2));
                        vec3 scaledlView = ProjToView(cameras[0], scaledlUV);

                        // float displacementFactor = lenght(scaledlView) / length(lView);
                        float displacementFactor = length(scaledlView);

                        // Reverse depth and V coordinates
                        vec4 lProj = ViewToProj(cameras[0], vec4(lView, 0.0f));
                        lProj.w *= -1;
                        lProj.y *= -1;
                        vec4 lView2 = ProjToView(cameras[0], lProj);
                        lView = lView2.xyz;
                        
                        const uint kMaxSearchDistance = 256;
                        const float bias = 0.01;
                        for (uint i = 4; i < kMaxSearchDistance; i++)
                        {
                            vec3 ViewSpaceSample = pViewSpace.xyz + float(i) * displacementFactor * lView;
                            vec4 ScreenSpaceSample = ViewToProj(cameras[0], vec4(ViewSpaceSample, 1.0f));
                            ScreenSpaceSample.xyz /= ScreenSpaceSample.w;
                            ScreenSpaceSample = ScreenSpaceSample / 2. + 0.5f; // Projective space to UV space

                            // Account for motion
                            ScreenSpaceSample.xy += Motion.xy;
                            
                            if (
                                ScreenSpaceSample.x < 0.0f || ScreenSpaceSample.x > 1.0f ||
                                ScreenSpaceSample.y < 0.0f || ScreenSpaceSample.y > 1.0f ||
                                ScreenSpaceSample.z < 0.0f || ScreenSpaceSample.z > 1.0f
                            )
                            {
                                SkyLight = vec3(1,0,0);
                                break;
                            }
                            
                            float SampledDepth = texture(texPreviousDepth, ScreenSpaceSample.xy).x;
                            if ((SampledDepth - Motion.z) < (ScreenSpaceSample.z ))
                            {
                                hit = true;
                                SkyLight = texture(texPreviousRadiance, ScreenSpaceSample.xy, /*Alpha*/ pow(PixRoughness, 1.f) * PreviousRadianceMips).xyz;
                                break;
                            }
                        }
                    }

                    if (hit)
                    {
                        SkyLight = mix(SkyLight, SampleSkylightColor(l,  0), PixRoughness);
                    }
                    else
                    {
                        SkyLight = SampleSkylightColor(l, 0);
                    }
                }
                else
                {
                    SkyLight = SampleSkylightColor(l, 0);
                }

                sum += (G1 > 0.0f && G2 > 0.0f) ? Reflectance * SkyLight : vec3(0.0f);
            }

            finalColor += (sum * PixAmbiantOcclusion) / float(IndirectLightingSampleCount);
        }
    }

    OutColor.xyz = finalColor;
#if GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT
    OutColor.w = opacity;
#else
    OutColor.w = 1.0;
#endif // GLTF_MATERIAL_OPACITY == GLTF_MATERIAL_TRANSPARENT


    // utMotion = vec3(0);
    
    // Motion by reprojection
    if (WriteMotionVectors > 0)
    {
        OutMotion = Motion;
    }
    else
    {
    }
}
#endif // FRAGMENT_SHADER