#pragma once
#include "template.h"
#include "tmpl8math.h"

namespace Tmpl8
{
    //Aligned to a cache line (32 bytes) 
	struct alignas(32) HitInfo
	{
		uint8_t matIndex = 0;
		float t = LARGE_FLOAT; //Hit distance
		float3 normal = { 0, 0, 0 };
		float3 albedo = { 0, 0, 0 };
	};
}