#version 430

// Pipeline matrix enums
#define DRAWCALL_MULTIDRAW_ARRAYS 0
#define DRAWCALL_MULTIDRAW_ELEMENTS 1

#ifdef COMPUTE_SHADER

#include "Include/Camera.glsl" 
#include "Include/MultiDraw.glsl"

// Draw command
// Buffer should be cleared to zero
layout(binding = 0, std430) buffer IndirectDrawBuffer
{
#if DRAWCALL_METHOD == DRAWCALL_MULTIDRAW_ARRAYS
    MultiDrawArraysParams cmd;
#elif DRAWCALL_METHOD == DRAWCALL_MULTIDRAW_ELEMENTS
    MultiDrawElementsParams cmd;
#endif // DRAWCALL_METHOD
};

// Transforms
layout(binding = 1, std430) readonly buffer InstancesTransforms
{
    TransformInstance objectMatrix[];
};

// Vertex Groups
layout(binding = 2, std430) readonly buffer InstancesVertexGroups
{
    VertexGroupInstance objectVertexGroups[];
};

// Instances
layout(binding = 3, std430) readonly buffer InstancesParams
{
    MultiDrawInstance Instances[];
};

// Cameras
layout(binding = 4, std430) readonly buffer CurrentCameras
{
    CameraData cameras[];
};

// Visible instance list
layout(binding = 5, std430) writeonly buffer VisibleInstanceIDs
{
    uint InstanceIDs[];
};

// MultiDraw params
layout(binding = 6) uniform MultiDrawFilterParams
{
    MultiDrawFilters filters;
};

uniform uint CameraIndex;
uniform uint GroupOffset;
uniform uint GroupSize;

layout(local_size_x = 256) in;
void main()
{
    uint localInstanceID = gl_GlobalInvocationID.x;
    if (localInstanceID >= GroupSize) return;
    
    uint instanceID = GroupOffset + localInstanceID;
    MultiDrawInstance instance = Instances[instanceID];
    
    // Perform culling tests
    // Early return if fails
    
    // Add the instance
    uint slot = atomicAdd(cmd.instanceCount, 1);
    InstanceIDs[slot] = instanceID;
    
    if (localInstanceID == 0)
    {
        cmd.count = objectVertexGroups[instance.VertexGroupIndex].VertexCount;
#if DRAWCALL_METHOD == DRAWCALL_MULTIDRAW_ARRAYS
        cmd.first = objectVertexGroups[instance.VertexGroupIndex].FirstVertex;
#elif DRAWCALL_METHOD == DRAWCALL_MULTIDRAW_ELEMENTS
        cmd.firstIndex = objectVertexGroups[instance.VertexGroupIndex].FirstVertex;
        cmd.baseVertex = 0;
#endif // DRAWCALL_METHOD
        cmd.baseInstance = 0;
    }
}

#endif // COMPUTE_SHADER