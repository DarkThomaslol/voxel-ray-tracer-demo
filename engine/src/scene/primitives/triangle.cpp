#include "scene/primitives/triangle.h"

namespace Tmpl8
{
	Triangle::Triangle(const float3 a, const float3 b, const float3 c, const float3 col) :
		v0(a), v1(b), v2(c)
	{
		SetColor(col);
	}

	bool Triangle::Intersect(const Ray& ray, HitInfo& hit) const
	{
		//Edge vectors from v0
		const float3 e1 = v1 - v0;
		const float3 e2 = v2 - v0;

		const float3 h = cross(ray.D, e2);
		const float a = dot(e1, h);

		//If a is near zero the ray is parallel so no intersection
		if (fabsf(a) < 1e-8f) return false;

		const float  f = 1.0f / a;

		const float3 s = ray.O - v0;

		//u must be in [0,1] to be inside the triangle
		const float  u = f * dot(s, h);
		if (u < 0 || u > 1) return false;

		const float3 q = cross(s, e1);

		//u + v must also stay <= 1
		const float  v = f * dot(ray.D, q);
		if (v < 0 || u + v > 1) return false;

		//t is distance along the ray to the intersection point
		const float t = f * dot(e2, q);
		//Reject if behind the ray origin or further then the current best hit
		if (t <= 0 || t >= hit.t) return false;

		//Fill hit info
		hit.t = t;
		hit.normal = normalize(cross(e1, e2)); //Flat face normal
		hit.albedo = GetColor();
		hit.matIndex = GetMaterial();
		return true;
	}

	void Triangle::GetAABB(float3& outMin, float3& outMax) const
	{
		//Take per axis min and max over all 3 vertices
		outMin = fminf(fminf(v0, v1), v2);
		outMax = fmaxf(fmaxf(v0, v1), v2);
	}
}
