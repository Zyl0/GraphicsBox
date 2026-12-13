#ifndef INCLUDE_GUARD_GLSL_MULTI_DRAW
#define INCLUDE_GUARD_GLSL_MULTI_DRAW

struct MultiDrawElementsParams
{
    uint  count;
    uint  instanceCount;
    uint  firstIndex;
    int  baseVertex;
    uint  baseInstance;
};

struct MultiDrawArraysParams
{
    uint  count;
    uint  instanceCount;
    uint  first;
    uint  baseInstance;
};

struct MultiDrawFilters
{
    uint MaterialFlagsRequire;
    uint MaterialFlagsExclude;
    
    uint FrustumCulling;
};

struct TransformInstance
{
    mat4 ModelToWorld;
    mat4 WorldToModel;
};

struct VertexGroupInstance
{
    vec3 BoundsMin;
    uint FirstVertex;
    
    vec3 BoundsMax;
    uint VertexCount;
};

struct MultiDrawInstance
{
    uint TransformIndex;
    uint MaterialIndex;
    uint VertexGroupIndex;
};

#endif // INCLUDE_GUARD_GLSL_MULTI_DRAW