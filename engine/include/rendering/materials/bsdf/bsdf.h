#pragma once

#include "rendering/materials/brdf/brdf_common.h"
#include "rendering/materials/brdf/brdf_distribution.h"
#include "rendering/materials/brdf/brdf_geometry.h"
#include "rendering/materials/brdf/brdf_evaluation.h"
#include "rendering/materials/brdf/brdf_transmission.h"
#include "rendering/materials/brdf/brdf_sampling.h"
#include "rendering/materials/brdf/brdf_sampling_uv.h"

#include "rendering/blue_noise.h"

namespace Tmpl8::BSDF
{
	using namespace BRDF;

	enum class LobeType : uint8_t
	{
		Diffuse,
		SpecularReflect,
		SpecularTransmit,
		PerfectMirror
	};

	struct BSDFSample
	{
		float3 direction;    //sampled direction
		float3 throughput;   //BSDF * cos / pdf already combined
		LobeType lobe;       //which lobe was chosen
		bool valid;          //false if sampling failed
		float offsetSign;    //+1 = offset along normal, -1 = offset against
	};

	//================================================================
	// SAMPLE BSDF
	// Unified: picks a lobe (diffuse / spec reflect / transmit),
	// samples a direction, returns throughput with pdf baked in
	//================================================================
	inline BSDFSample Sample(
		const float3& viewDir,
		const float3& rayDir,
		const TangentFrame& frame,
		const Material& mat,
		uint& seed)
	{
		BSDFSample result;
		result.valid = false;
		result.offsetSign = 1.0f;

		//Perfect mirror shortcut
		if (mat.roughness < 0.01f && mat.transparency <= 0.0f)
		{
			const float3 effectiveF0 = lerp(float3(0.04f), mat.F0, mat.metallic);
			const float3 F = FresnelSchlick(max(0.0f, dot(viewDir, frame.N)), effectiveF0);
			result.direction = reflect(rayDir, frame.N);
			result.throughput = F;
			result.lobe = LobeType::PerfectMirror;
			result.valid = true;
			result.offsetSign = 1.0f;
			return result;
		}

		//Compute lobe selection probabilities
		const float specWeight = clamp(mat.metallic + (1.0f - mat.metallic) * 0.04f, 0.1f, 0.9f);
		const float transWeight = mat.transparency;

		//Normalize probabilities
		const float totalWeight = specWeight + (1.0f - specWeight) + transWeight;
		const float pSpec = specWeight / totalWeight;
		const float pDiffuse = (1.0f - specWeight) / totalWeight;
		const float pTrans = transWeight / totalWeight;

		const float r = RandomFloat(seed);

		//Transmission lobe
		if (r < pTrans)
		{
			const bool entering = dot(rayDir, frame.N) < 0.0f;
			const float3 outN = entering ? frame.N : -frame.N;
			const float n1 = entering ? 1.0f : mat.ior;
			const float n2 = entering ? mat.ior : 1.0f;
			const float eta = n1 / n2;

			const float cosTheta = fabsf(dot(rayDir, outN));
			const float fresnel = FresnelDielectric(cosTheta, n1, n2);

			if (RandomFloat(seed) > fresnel)
			{
				//Refract
				float3 refracted = Refract(rayDir, outN, eta);
				if (dot(refracted, refracted) < 0.001f)
				{
					//Total internal reflection fallback
					result.direction = reflect(rayDir, outN);
					result.offsetSign = 1.0f;
				}
				else
				{
					result.direction = refracted;
					result.offsetSign = -1.0f;
				}
			}
			else
			{
				//Fresnel reflection
				result.direction = reflect(rayDir, outN);
				result.offsetSign = 1.0f;
			}

			result.throughput = mat.albedo / pTrans;
			result.lobe = LobeType::SpecularTransmit;
			result.valid = true;
			return result;
		}

		//Specular reflection lobe
		if (r < pTrans + pSpec)
		{
			const float3 L = SampleGGX(viewDir, frame, mat, seed);
			ShadingContext ctx = ShadingContext::Create(frame, viewDir, L);
			if (ctx.IsBackFace())
			{
				result.valid = false;
				return result;
			}

			const float3 brdf = Evaluate(ctx, mat);
			const float pdfGGX = max(PDF(ctx, mat), 0.0001f);
			const float pdfCosine = max(ctx.NdotL * INVPI, 0.0001f);
			const float combinedPdf = pSpec * pdfGGX + pDiffuse * pdfCosine;

			result.direction = L;
			result.throughput = clamp(brdf * ctx.NdotL / combinedPdf, float3(0.0f), float3(8.0f));
			result.lobe = LobeType::SpecularReflect;
			result.valid = true;
			result.offsetSign = 1.0f;
			return result;
		}

		//Diffuse lobe
		{
			const float3 L = SampleCosineHemisphere(frame, seed);
			ShadingContext ctx = ShadingContext::Create(frame, viewDir, L);
			if (ctx.IsBackFace())
			{
				result.valid = false;
				return result;
			}

			const float3 brdf = Evaluate(ctx, mat);
			const float pdfGGX = max(PDF(ctx, mat), 0.0001f);
			const float pdfCosine = max(ctx.NdotL * INVPI, 0.0001f);
			const float combinedPdf = pSpec * pdfGGX + pDiffuse * pdfCosine;

			result.direction = L;
			result.throughput = clamp(brdf * ctx.NdotL / combinedPdf, float3(0.0f), float3(8.0f));
			result.lobe = LobeType::Diffuse;
			result.valid = true;
			result.offsetSign = 1.0f;
			return result;
		}
	}

	//================================================================
	// SAMPLE BSDF — Blue Noise variant
	//================================================================
	inline BSDFSample Sample_BlueNoise(
		const float3& viewDir,
		const float3& rayDir,
		const TangentFrame& frame,
		const Material& mat,
		int x, int y, int frameIdx, int dimOffset,
		Surface* blueNoise)
	{
		BSDFSample result;
		result.valid = false;
		result.offsetSign = 1.0f;

		//Perfect mirror shortcut
		if (mat.roughness < 0.01f && mat.transparency <= 0.0f)
		{
			const float3 effectiveF0 = lerp(float3(0.04f), mat.F0, mat.metallic);
			const float3 F = FresnelSchlick(max(0.0f, dot(viewDir, frame.N)), effectiveF0);
			result.direction = reflect(rayDir, frame.N);
			result.throughput = F;
			result.lobe = LobeType::PerfectMirror;
			result.valid = true;
			return result;
		}

		const float specWeight = clamp(mat.metallic + (1.0f - mat.metallic) * 0.04f, 0.1f, 0.9f);
		const float transWeight = mat.transparency;
		const float totalWeight = specWeight + (1.0f - specWeight) + transWeight;
		const float pSpec = specWeight / totalWeight;
		const float pDiffuse = (1.0f - specWeight) / totalWeight;
		const float pTrans = transWeight / totalWeight;

		float2 bnChoice = BlueNoiseSample(blueNoise, x, y, frameIdx, dimOffset);
		float2 bnDir = BlueNoiseSample(blueNoise, x, y, frameIdx, dimOffset + 1);
		float2 bnTrans = BlueNoiseSample(blueNoise, x, y, frameIdx, dimOffset + 2);

		//Transmission
		if (bnChoice.x < pTrans)
		{
			const bool entering = dot(rayDir, frame.N) < 0.0f;
			const float3 outN = entering ? frame.N : -frame.N;
			const float n1 = entering ? 1.0f : mat.ior;
			const float n2 = entering ? mat.ior : 1.0f;
			const float eta = n1 / n2;

			const float cosTheta = fabsf(dot(rayDir, outN));
			const float fresnel = FresnelDielectric(cosTheta, n1, n2);

			if (bnTrans.x > fresnel)
			{
				float3 refracted = Refract(rayDir, outN, eta);
				if (dot(refracted, refracted) < 0.001f)
				{
					result.direction = reflect(rayDir, outN);
					result.offsetSign = 1.0f;
				}
				else
				{
					result.direction = refracted;
					result.offsetSign = -1.0f;
				}
			}
			else
			{
				result.direction = reflect(rayDir, outN);
				result.offsetSign = 1.0f;
			}

			result.throughput = mat.albedo / pTrans;
			result.lobe = LobeType::SpecularTransmit;
			result.valid = true;
			return result;
		}

		//Specular
		if (bnChoice.x < pTrans + pSpec)
		{
			const float3 L = SampleGGX_FromUV(viewDir, frame, mat, bnDir);
			ShadingContext ctx = ShadingContext::Create(frame, viewDir, L);
			if (ctx.IsBackFace()) { result.valid = false; return result; }

			const float3 brdf = Evaluate(ctx, mat);
			const float pdfGGX = max(PDF(ctx, mat), 0.0001f);
			const float pdfCosine = max(ctx.NdotL * INVPI, 0.0001f);
			const float combinedPdf = pSpec * pdfGGX + pDiffuse * pdfCosine;

			result.direction = L;
			result.throughput = clamp(brdf * ctx.NdotL / combinedPdf, float3(0.0f), float3(8.0f));
			result.lobe = LobeType::SpecularReflect;
			result.valid = true;
			return result;
		}

		//Diffuse
		{
			const float3 L = SampleCosineHemisphere_FromUV(frame, bnDir);
			ShadingContext ctx = ShadingContext::Create(frame, viewDir, L);
			if (ctx.IsBackFace()) { result.valid = false; return result; }

			const float3 brdf = Evaluate(ctx, mat);
			const float pdfGGX = max(PDF(ctx, mat), 0.0001f);
			const float pdfCosine = max(ctx.NdotL * INVPI, 0.0001f);
			const float combinedPdf = pSpec * pdfGGX + pDiffuse * pdfCosine;

			result.direction = L;
			result.throughput = clamp(brdf * ctx.NdotL / combinedPdf, float3(0.0f), float3(8.0f));
			result.lobe = LobeType::Diffuse;
			result.valid = true;
			return result;
		}
	}
}