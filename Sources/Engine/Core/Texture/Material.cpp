#include "Chicane/Core/Texture/Material.reflected.hpp"

namespace Chicane
{

    TextureMaterial toTextureMaterial(const String& inValue)
    {
        if (inValue.equals("AmbientOcclusion"))
        {
            return TextureMaterial::AmbientOcclusion;
        }

        if (inValue.equals("Normal"))
        {
            return TextureMaterial::Normal;
        }

        if (inValue.equals("Roughness"))
        {
            return TextureMaterial::Roughness;
        }

        if (inValue.equals("Metalness"))
        {
            return TextureMaterial::Metalness;
        }

        if (inValue.equals("Height"))
        {
            return TextureMaterial::Height;
        }

        if (inValue.equals("Specular"))
        {
            return TextureMaterial::Specular;
        }

        if (inValue.equals("Opacity"))
        {
            return TextureMaterial::Opacity;
        }

        if (inValue.equals("Refraction"))
        {
            return TextureMaterial::Refraction;
        }

        if (inValue.equals("SelfIllumination"))
        {
            return TextureMaterial::SelfIllumination;
        }

        if (inValue.equals("Bump"))
        {
            return TextureMaterial::Bump;
        }

        if (inValue.equals("Reflection"))
        {
            return TextureMaterial::Reflection;
        }

        if (inValue.equals("Albedo") || inValue.equals("Texture"))
        {
            return TextureMaterial::Albedo;
        }

        return TextureMaterial::Count;
    }
}
