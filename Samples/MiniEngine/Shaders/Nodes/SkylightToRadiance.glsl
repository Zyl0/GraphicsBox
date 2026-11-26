#version 450

// Vertex Shader
#include "Passes/ScreenTriangle.glsl"

#ifdef FRAGMENT_SHADER

#include "Include/Camera.glsl"

layout(binding = 0, std430) readonly buffer Cameras
{
    CameraData cameras[];
};

// Skylight method switch
#ifdef USE_CUBEMAP_SKYLIGHT
#include "Skylight/CubemapSkylight.glsl"
#endif // USE_CUBEMAP_SKYLIGHT
#ifdef USE_HDRI_SKYLIGHT
#include "Skylight/HDRISkylight.glsl"
#endif // USE_HDRI_SKYLIGHT

layout(location = 0) in vec2 UV;
layout(location = 1) in vec2 UVProj;

out vec4 OutColor;

void main()
{
    vec2 screenspacePos = UVProj;
    screenspacePos.y *= -1;
    
    vec4 worldPointH = ProjToWorld(cameras[0], vec4(screenspacePos, 1.0, 1.0));
    vec3 worldPoint  = worldPointH.xyz / worldPointH.w;
    
    vec3 Direction = normalize(worldPoint - CameraWorldPosition(cameras[0]));
    OutColor.xyz = SampleSkylightColor(Direction);
    OutColor.w = 1.0f;
}

#endif // FRAGMENT_SHADER