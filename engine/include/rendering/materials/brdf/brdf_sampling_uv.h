#pragma once
#include "template.h"
#include "rendering/materials/material.h"
#include "rendering/materials/brdf/brdf_common.h"

namespace Tmpl8::BRDF
{
    //================================================================
    // SAMPLE GGX FROM UV (Blue Noise)
    //================================================================
    inline float3 SampleGGX_FromUV(const float3& viewDir, const TangentFrame& frame, const Material& mat, float2 uv)
    {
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

        //Use uv.x and uv.y instead of RandomFloat(seed)
        const float phi = 2.0f * PI * uv.x;
        const float cosPhi = cosf(phi);
        const float sinPhi = sinf(phi);

        const float cosTheta = sqrtf((1.0f - uv.y) /
            (1.0f + (alphaX * alphaX * cosPhi * cosPhi +
                alphaY * alphaY * sinPhi * sinPhi) * uv.y - uv.y));
        const float sinTheta = sqrtf(max(0.0f, 1.0f - cosTheta * cosTheta));

        const float3 H_local = normalize(float3(
            alphaX * sinTheta * cosPhi,
            alphaY * sinTheta * sinPhi,
            cosTheta
        ));

        const float3 H_world = frame.T * H_local.x + frame.B * H_local.y + frame.N * H_local.z;
        return reflect(viewDir, H_world);
    }

    //================================================================
    // SAMPLE COSINE HEMISPHERE FROM UV (Blue Noise)
    //================================================================
    inline float3 SampleCosineHemisphere_FromUV(const TangentFrame& frame, float2 uv)
    {
        //Same concentric disk mapping, just using uv instead of RandomFloat
        const float a = 2.0f * uv.x - 1.0f;
        const float b = 2.0f * uv.y - 1.0f;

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