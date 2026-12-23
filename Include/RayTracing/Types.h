#pragma once
#include "Math/Matrix.h"
#include "Math/Vector.h"
#include "MathSimt/Matrix.h"
#include "MathSimt/Vector.h"

struct Ray
{
    alignas(16) Math::Vector3f origin;
    alignas(16) Math::Vector3f direction;
    float distance;
};

template<size_t ThreadCount>
struct RayWave
{
    Math::Simt::Vector3<float, ThreadCount> origin;
    Math::Simt::Vector3<float, ThreadCount> direction;
    Math::Simt::Scalar<float, ThreadCount> distance;
};

template <typename type>
INLINE Ray operator * (const Math::Matrix4t<type>& M, const Ray& ray)
{
    Ray r;
    Math::Vector4t<type> v;
    
    v = M * Math::Vector4t<type>(ray.origin, type(1));
    r.origin = v.xyz() / v.w;
    
    v = M * Math::Vector4t<type>(ray.origin + ray.distance * ray.direction, type(1));
    v.xyz() /= v.w;
    
    Math::Vector3t<type> d = v.xyz() - r.origin;
    r.direction = Normalize(d);
    r.distance = Magnitude(d);
    
    return r;
}

template<typename DataType, size_t ThreadCount> requires(std::is_arithmetic_v<DataType>)
INLINE Ray operator * (const Math::Matrix4t<DataType>& M, const RayWave<ThreadCount>& ray)
{
    Ray r;
    Math::Simt::Vector4<DataType, ThreadCount> v;
    
    v = M * Math::Simt::Vector4<DataType, ThreadCount>(ray.origin, DataType(1));
    r.origin = v.xyz() / v.w;
    
    v = M * Math::Simt::Vector4<DataType, ThreadCount>(ray.origin + ray.distance * ray.direction, DataType(1));
    v.xyz() /= v.w;
    
    Math::Simt::Vector3<DataType, ThreadCount> d = v.xyz() - r.origin;
    r.direction = Normalize(d);
    r.distance = Magnitude(d);
    
    return r;
}

template<typename DataType, size_t ThreadCount> requires(std::is_arithmetic_v<DataType>)
INLINE Ray operator * (const Math::Simt::Matrix4<DataType, ThreadCount>& M, const Ray& ray)
{
    Ray r;
    Math::Simt::Vector4<DataType, ThreadCount> v;
    
    v = M * Math::Simt::Vector4<DataType, ThreadCount>(ray.origin, DataType(1));
    r.origin = v.xyz() / v.w;
    
    v = M * Math::Simt::Vector4<DataType, ThreadCount>(ray.origin + ray.distance * ray.direction, DataType(1));
    v.xyz() /= v.w;
    
    Math::Simt::Vector3<DataType, ThreadCount> d = v.xyz() - r.origin;
    r.direction = Normalize(d);
    r.distance = Magnitude(d);
    
    return r;
}