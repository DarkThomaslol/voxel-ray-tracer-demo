#pragma once
#include "tmpl8math.h"
#include "scene/scene.h"
#include "scene/primitives/primitive_manager.h"

#include "rendering/materials/brdf/brdf_common.h"
#include "rendering/materials/brdf/brdf_evaluation.h"
#include "rendering/materials/material.h"

#include "scene/lights/light_sample.h"

namespace Tmpl8::Lights
{
   //================================================================
   // EVALUATE LIGHT CONTRIBUTION
   // Tests occlusion and evaluates BRDF for a light sample
   //================================================================
    inline float3 EvaluateLight(
        const LightSample& sample,
        const BRDF::TangentFrame& frame,
        const float3& viewDir,
        const Material& mat,
        const float3& hitPoint,
        const Scene& scene,
        const PrimitiveManager& primManager,
        const MaterialManager& matManager,
        float3& transmittance)
    {
        //Invalid sample
        if (!sample.valid) return float3(0.0f);

        //Build shading context for this light direction
        BRDF::ShadingContext ctx = BRDF::ShadingContext::Create(frame, viewDir, sample.direction);
        if (ctx.IsBackFace()) return float3(0.0f);

        //Shadow test
        Ray shadowRay(hitPoint + sample.direction * 0.01f, sample.direction);
        bool occluded = scene.IsOccluded(shadowRay, sample.distance - 0.001f, matManager, transmittance);
        if (!occluded) occluded = primManager.IsOccluded(shadowRay, sample.distance, matManager, transmittance);
        if (occluded) return float3(0.0f);

        //Light contribution = BRDF * cos(theta) * radiance
        const float3 brdf = BRDF::Evaluate(ctx, mat);
        return brdf * ctx.NdotL * sample.radiance;
    }
}