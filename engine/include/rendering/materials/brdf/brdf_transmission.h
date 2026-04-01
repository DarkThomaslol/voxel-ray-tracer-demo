#pragma once
#include "template.h"

namespace Tmpl8::BRDF
{
    //================================================================
    // REFRACT: Snell's Law
    // Computes refracted ray direction
    // Returns float3(0) if total internal reflection occurs
    //================================================================
    inline float3 Refract(const float3& incident, const float3& normal, float eta)
    {
        //eta = n1/n2 (ratio of indices of refraction)
        float cosi = dot(-incident, normal);
        float sint2 = eta * eta * (1.0f - cosi * cosi);

        //Check for total internal reflection
        if (sint2 > 1.0f) return float3(0);

        float cost = sqrtf(1.0f - sint2);
        return eta * incident + (eta * cosi - cost) * normal;
    }

    //================================================================
    // F: DIELECTRIC FRESNEL (for glass/water)
    // Schlick approximation for transparent materials
    //================================================================
    inline float FresnelDielectric(float cosTheta, float eta1, float eta2)
    {
        float R0 = pow2f((eta1 - eta2) / (eta1 + eta2));
        return R0 + (1.0f - R0) * pow5f(1.0f - cosTheta);
    }
}