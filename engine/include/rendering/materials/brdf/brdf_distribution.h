#pragma once
#include "template.h"
#include "rendering/materials/material.h"
#include "rendering/materials/brdf/brdf_common.h"

namespace Tmpl8::BRDF
{
	//================================================================
	// D: GGX/TROWBRIDGE-REITZ NORMAL DISTRIBUTION
	// Describes microfacet orientation distribution
	//================================================================
	inline float DistributionGGX(const ShadingContext& ctx, const Material& mat)
	{
		if (ctx.NdotH < 0.001f) return 0.0f;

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

		//Anisotropic GGX distribution
		const float Hx = dot(ctx.H, ctx.frame.T);
		const float Hy = dot(ctx.H, ctx.frame.B);
		const float denom =
			(Hx * Hx) / (alphaX * alphaX) +
			(Hy * Hy) / (alphaY * alphaY) +
			(ctx.NdotH * ctx.NdotH);

		return 1.0f / (PI * alphaX * alphaY * denom * denom);
	}
}