#pragma once
#include "template.h"
#include "rendering/materials/material.h"

namespace Tmpl8::BRDF
{
	//================================================================
	// TANGENT FRAME
	// Orthonormal basis for surface shading
	//================================================================
	struct TangentFrame
	{
		float3 N;  //Normal
		float3 T;  //Tangent
		float3 B;  //Bitangent

		//Build frame from normal only (procedural tangents)
		static TangentFrame FromNormal(const float3& normal)
		{
			TangentFrame frame;
			frame.N = normal;

			const float3 refA = float3(0.0f, 0.0f, 1.0f);
			const float3 refB = float3(1.0f, 0.0f, 0.0f);

			const float blendA = fabsf(dot(normal, refA));
			const float blend = smoothstep(0.97f, 1.0f, blendA);
			const float3 worldRef = normalize(refA * (1.0f - blend) + refB * blend);

			frame.T = normalize(worldRef - dot(worldRef, normal) * normal);
			frame.B = cross(frame.N, frame.T);

			return frame;
		}
	};

	//================================================================
	// SHADING CONTEXT
	// Pre-computed values shared across BRDF calculations
	//================================================================
	struct ShadingContext
	{
		TangentFrame frame;  //Surface coordinate system

		float3 V;   //View direction (toward camera)
		float3 L;   //Light direction (sampled or known)
		float3 H;   //Half vector

		//Pre-computed dot products
		float NdotV;
		float NdotL;
		float NdotH;
		float VdotH;
		float LdotH;

		//Create context from view and light directions
		static ShadingContext Create(
			const TangentFrame& tangentFrame,
			const float3& viewDir,
			const float3& lightDir)
		{
			ShadingContext ctx;
			ctx.frame = tangentFrame;
			ctx.V = viewDir;
			ctx.L = lightDir;
			ctx.H = normalize(viewDir + lightDir);

			//Compute all dot products once
			ctx.NdotV = max(0.0f, dot(ctx.frame.N, ctx.V));
			ctx.NdotL = max(0.0f, dot(ctx.frame.N, ctx.L));
			ctx.NdotH = max(0.0f, dot(ctx.frame.N, ctx.H));
			ctx.VdotH = max(0.0f, dot(ctx.V, ctx.H));
			ctx.LdotH = max(0.0f, dot(ctx.L, ctx.H));

			return ctx;
		}

		//Utility checks
		bool IsBackFace() const { return NdotL <= 0.0f; }
		bool IsGrazing() const { return NdotV < 0.001f || NdotL < 0.001f; }
	};

	//================================================================
	// ANISOTROPY CONVERSION
	// Convert single anisotropy value to two roughness values
	//================================================================
	inline void AnisotropyToRoughness(
		float roughness, float anisotropy,
		float& outX, float& outY)
	{
		//Map anisotropy to aspect ratio
		//0 = isotropic (outX = outY)
		const float aspect = sqrtf(1.0f - fabsf(anisotropy) * 0.9f);
		if (anisotropy >= 0.0f)
		{
			//Positive: tangent is rough, bitangent is smooth
			outX = clamp(roughness / aspect, 0.05f, 1.0f);
			outY = clamp(roughness * aspect, 0.05f, 1.0f);
		}
		else
		{
			//Negative: tangent is smooth, bitangent is rough
			outX = clamp(roughness * aspect, 0.05f, 1.0f);
			outY = clamp(roughness / aspect, 0.05f, 1.0f);
		}
	}
}