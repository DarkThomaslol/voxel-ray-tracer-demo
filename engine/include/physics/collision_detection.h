#pragma once
#include "template.h"
#include "scene/scene.h"
#include "core/ray.h"
#include "core/hit_info.h"

namespace Tmpl8
{
	inline bool SphereCast(
		const Scene& scene,
		const float3& pos, float radius,
		const float3& velocity,
		float3& outNormal, float& outDepth)
	{
		const float3 directions[] = {
			{0, -1, 0}, {0, 1, 0}, //down, up
			{1, 0, 0}, {-1, 0, 0}, //right, left
			{0, 0, 1}, {0, 0, -1}, //forward, back
			normalize(float3(1, -1, 0)), //diagonals
			normalize(float3(-1, -1, 0))
		};
		const uint dirCount = sizeof(directions) / sizeof(directions[0]);

		bool hit = false;
		outNormal = float3(0.f);
		outDepth = 0.f;

		//General ray collision detection
		for (uint i = 0; i < dirCount; i++)
		{
			Ray ray(pos, directions[i]);
			HitInfo hitInfo;
			scene.FindNearest(ray, hitInfo);

			if (hitInfo.t > radius) continue;

			outNormal += hitInfo.normal;
			outDepth = max(outDepth, radius - hitInfo.t);
			hit = true;
		}

		//Cast a ray along the velocity
		if (length(velocity) > 0.001f)
		{
			Ray ray(pos, normalize(velocity));
			HitInfo hitInfo;
			scene.FindNearest(ray, hitInfo);

			if (hitInfo.t <= radius)
			{
				outNormal += hitInfo.normal;
				outDepth = max(outDepth, radius - hitInfo.t);
				hit = true;
			}
		}

		if (hit) outNormal = normalize(outNormal);
		return hit;
	}
}