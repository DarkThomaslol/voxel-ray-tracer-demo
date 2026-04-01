#pragma once
#include "primitive.h"

namespace Tmpl8
{
	class Sphere : public Primitive
	{
	public:
		explicit Sphere(const float3 pos = { 0 }, const float3 col = { 1 }, const float r = 0.1f);
		~Sphere() = default;

		bool Intersect(const Ray& ray, HitInfo& hit) const override;

		void GetAABB(float3& outMin, float3& outMax) const override;

		float3 position;
		float radius;
		int physicsIndex = -1; // -1 means no physics
	};
}