#pragma once
#include "template.h"
#include "tmpl8math.h"

namespace Tmpl8 {

	struct Ray
	{
		Ray(const float3 origin, const float3 direction) :
			O(origin),
			D(normalize(direction))
		{
			rD = float3(1.f / D.x, 1.f / D.y, 1.f / D.z);
			//Extract sign bits as 0.0 / 1.0 floats for DDA step computation
			Dsign = float3(
				(float)(*(uint*)&D.x >> 31),
				(float)(*(uint*)&D.y >> 31),
				(float)(*(uint*)&D.z >> 31)
			);
		}

		float3 O; //Ray origin
		float3 D; //Ray direction (normalized)
		float3 rD; //Reciprocal ray direction (1/D)
		float3 Dsign; //Component-wise sign of D as 0.0 or 1.0
	};
};