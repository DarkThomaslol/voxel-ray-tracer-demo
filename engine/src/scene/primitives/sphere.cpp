#include "scene/primitives/sphere.h"

namespace Tmpl8
{
	Sphere::Sphere(const float3 pos, const float3 col, const float r) :
		position(pos), radius(r)
	{
		SetColor(col);
	}

	bool Sphere::Intersect(const Ray& ray, HitInfo& hit) const
	{
		const float3 center = position - ray.O;
		float t = dot(center, ray.D);
		const float3 q = center - t * ray.D;
		const float p = dot(q, q);
		const float r2 = radius * radius;

		if (p > r2) return false;

		t -= sqrtf(r2 - p);
		if (t <= 0 || t >= hit.t) return false; //Behind or further then current best

		hit.t = t;
		hit.normal = normalize(ray.O + t * ray.D - position);
		hit.albedo = GetColor();
		hit.matIndex = GetMaterial();
		return true;
	}

	void Sphere::GetAABB(float3& outMin, float3& outMax) const
	{
		outMin = position - radius;
		outMax = position + radius;
	}
}