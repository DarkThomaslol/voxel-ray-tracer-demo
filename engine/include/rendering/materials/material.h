#pragma once
#include "template.h"

namespace Tmpl8
{
	struct Material
	{
        float3 albedo;          //Base color
        float3 F0;              //Base reflectivity
        float roughness;        //Surface roughness (0=mirror, 1=rough)
        float anisotropy;       //Anisotropic stretch (-1 to 1, 0=isotropic)
        float metallic;         //Metal vs dielectric (0=plastic, 1=metal)
        float transparency;     //Transparency (0=opaque, 1=glass)
        float ior;              //Index of refraction (1.0=air, 1.5=glass, 1.33=water)
	};
}