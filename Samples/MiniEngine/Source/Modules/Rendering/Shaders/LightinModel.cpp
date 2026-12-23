#include "Modules/Rendering/Shaders/LightinModel.h"

namespace Rendering
{
    Math::Vector3f fDielectrical(const Math::Vector3f& DiffuseColor, float pdf, const Math::Vector3f& F)
    {
        return ((1.f - F) * DiffuseColor / static_cast<float>(M_PI)) + (F * pdf);
    }

    Math::Vector3f fDielectricalIndirect(const Math::Vector3f& DiffuseColor, float pdf, const Math::Vector3f& F)
    {
        return F * pdf * DiffuseColor;
    }

    Math::Vector3f fMetallic(float pdf, const Math::Vector3f& F)
    {
        return F * pdf;
    }

    Math::Vector3f fMetallicIndirect(float pdf, const Math::Vector3f& F)
    {
        return F * pdf;
    }
}
