#pragma once
#include "primitive.h"

namespace Tmpl8
{
	class Triangle : public Primitive
	{
	public:
		explicit Triangle(const float3 a = { 0 }, const float3 b = { 0 }, const float3 c = { 0 }, const float3 col = { 1 });
		~Triangle() = default;
	
		bool Intersect(const Ray& ray, HitInfo& hit) const override;

		void GetAABB(float3& outMin, float3& outMax) const override;

		float3 v0, v1, v2;
	};
}