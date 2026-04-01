#pragma once
#include "template.h"
#include "rendering/materials/material.h"
#include "rendering/materials/brdf/brdf_common.h"
#include "rendering/materials/brdf/brdf_distribution.h"
#include "rendering/materials/brdf/brdf_geometry.h"

namespace Tmpl8::BRDF
{
	//================================================================
	// F: FRESNEL-SCHLICK APPROXIMATION
	// Approximates Fresnel reflection for conductors and dielectrics
	//================================================================
	inline float3 FresnelSchlick(float cosTheta, const float3& F0)
	{
		//Schlick's approximation
		return F0 + (float3(1.0f) - F0) * pow5f(1.0f - cosTheta);
	}

	//================================================================
	// EVALUATE: Cook-Torrance Microfacet BRDF
	// Combines D, G, F terms with Lambert diffuse
	//================================================================
	inline float3 Evaluate(const ShadingContext& ctx, const Material& mat)
	{
		//Early exit for grazing angles
		if (ctx.IsGrazing()) return float3(0.0f);

		//SPECULAR: Cook-Torrance (D * G * F) / (4 * NdotV * NdotL)
		float D = DistributionGGX(ctx, mat);
		float G = GeometrySmith(ctx, mat);
		const float3 effectiveF0 = lerp(float3(0.04f), mat.F0, mat.metallic);
		float3 F = FresnelSchlick(ctx.VdotH, effectiveF0);

		float3 specular = (D * G * F) / (4.0f * ctx.NdotV * ctx.NdotL + 0.0001f);

		//DIFFUSE: Lambert with energy conservation
		//kD = energy not reflected (available for diffuse)
		//Metals have no diffuse (metallic parameter kills it)
		float3 kD = (float3(1.0f) - F) * (1.0f - mat.metallic);
		float3 diffuse = kD * mat.albedo * INVPI;

		//Combine diffuse and specular
		return diffuse + specular;
	}

	//================================================================
	// PDF: Probability Density Function
	// For Monte Carlo: contribution = BRDF * cos(theta) / PDF
	//================================================================
	inline float PDF(const ShadingContext& ctx, const Material& mat)
	{
		float D = DistributionGGX(ctx, mat);

		//Convert from half-vector PDF to light direction PDF
		return (D * ctx.NdotH) / (4.0f * ctx.VdotH + 0.0001f);
	}
}