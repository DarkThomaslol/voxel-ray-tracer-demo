#pragma once
#include "template.h"

namespace Tmpl8
{
	//================================================================
    // BEER-LAMBERT
	// Made by Niek
    //================================================================
	inline void ApplyBeerLambert(
		float3& transmittance, const float3& albedo, 
		const float density, const float segmentLength)
	{
		//Clamp base color away from 0 to avoid log(0)
		const float3 safeColor = float3(
			max(albedo.x, 1e-4f),
			max(albedo.y, 1e-4f),
			max(albedo.z, 1e-4f));
		//Per-channel absorption coefficient derived from base color
		const float3 sigma = float3(
			-logf(safeColor.x),
			-logf(safeColor.y),
			-logf(safeColor.z));

		//Beer-Lambert: T = exp(-sigma * density * distance)
		transmittance *= float3(
			expf(-sigma.x * density * segmentLength),
			expf(-sigma.y * density * segmentLength),
			expf(-sigma.z * density * segmentLength));
	}
}