#pragma once
#include "template.h"
#include "rendering/materials/material.h"
#include "rendering/materials/brdf/brdf_common.h"

namespace Tmpl8::BRDF
{
	//================================================================
	// G: SMITH MASKING-SHADOWING FUNCTION
	// Accounts for microfacet self-shadowing
	//================================================================
	inline float GeometrySmith(const ShadingContext& ctx, const Material& mat)
	{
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

		//Lambda function: measures masked microfacet area
		auto Lambda = [&](const float3& w) -> float {
			//Transform direction to tangent space
			const float wx = dot(w, ctx.frame.T);
			const float wy = dot(w, ctx.frame.B);
			const float wz = dot(w, ctx.frame.N);

			if (wz <= 0.0f) return 0.0f;

			const float alpha2 = 
				(wx * wx * alphaX * alphaX +
				wy * wy * alphaY * alphaY) /
				(wz * wz);

			return (-1.0f + sqrtf(1.0f + alpha2)) * 0.5f;
			};

		//Smith's shadowing-masking: G1(V) * G1(L)
		return 1.0f / (1.0f + Lambda(ctx.V) + Lambda(ctx.L));
	}
}