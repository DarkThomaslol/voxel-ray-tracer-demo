#pragma once
#include "template.h"
#include "rendering/materials/material.h"
#include "rendering/materials/brdf/brdf_common.h"

namespace Tmpl8::BRDF
{
    //================================================================
    // SAMPLE GGX
    // Importance sample the GGX distribution
    // Returns sampled light direction for next ray
    //================================================================
    inline float3 SampleGGX(const float3& viewDir, const TangentFrame& frame, const Material& mat, uint& seed)
    {
        //Special case: perfect mirror (avoid numerical issues)
        if (mat.roughness < 0.01f) {
            return reflect(viewDir, frame.N);
        }

        float alphaX, alphaY;

        if (mat.anisotropy != 0)
        {
            float roughnessX, roughnessY;
            AnisotropyToRoughness(mat.roughness, mat.anisotropy, roughnessX, roughnessY);

            alphaX = roughnessX * roughnessX;
            alphaY = roughnessY * roughnessY;
        }
        else
        {
            alphaX = mat.roughness * mat.roughness;
            alphaY = alphaX;
        }

        //Generate random numbers
        const float r1 = RandomFloat(seed);
        const float r2 = RandomFloat(seed);
        const float phi = 2.0f * PI * r1;
        const float cosPhi = cosf(phi);
        const float sinPhi = sinf(phi);

        //Sample spherical coordinates from GGX distribution
        const float cosTheta = sqrtf((1.0f - r2) /
            (1.0f + (alphaX * alphaX * cosPhi * cosPhi +
                alphaY * alphaY * sinPhi * sinPhi) * r2 - r2));
        const float sinTheta = sqrtf(max(0.0f, 1.0f - cosTheta * cosTheta));

        //Construct half-vector in tangent space
        const float3 H_local = normalize(float3(
            alphaX * sinTheta * cosPhi,
            alphaY * sinTheta * sinPhi,
            cosTheta
        ));

        //Transform half-vector to world space
        const float3 H_world = frame.T * H_local.x + frame.B * H_local.y + frame.N * H_local.z;

        //Reflect view direction around H to get sampled light direction
        return reflect(viewDir, H_world);
    }

    //================================================================
    // SAMPLE COSINE HEMISPHERE
    // For diffuse/rough materials
    //================================================================
    inline float3 SampleCosineHemisphere(const TangentFrame& frame, uint& seed)
    {
        //Cosine weighted hemisphere sampling using seeded RNG
        const float r1 = RandomFloat(seed);
        const float r2 = RandomFloat(seed);

        //Avoid trig using concentric disk mapping
        const float a = 2.0f * r1 - 1.0f;
        const float b = 2.0f * r2 - 1.0f;

        float r, theta;
        if (a * a > b * b) { r = a; theta = (PI / 4.0f) * (b / a); }
        else if (b != 0.0f) { r = b; theta = (PI / 2.0f) - (PI / 4.0f) * (a / b); }
        else { r = 0; theta = 0; }

        const float x = r * cosf(theta);
        const float y = r * sinf(theta);
        const float z = sqrtf(max(0.0f, 1.0f - r * r));

        return frame.T * x + frame.B * y + frame.N * z;
    }
}