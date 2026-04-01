#pragma warning(push)
#pragma warning(disable: 4996)
#define TINYBVH_IMPLEMENTATION
#ifndef __AVX__
#define __AVX__
#endif
#ifndef __AVX2__
#define __AVX2__
#endif
#ifndef __FMA__
#define __FMA__
#endif
#include "tiny_bvh.h"
#pragma warning(pop)
#include "scene/primitives/primitive_manager.h"
#include "core/sampling.h"

namespace Tmpl8
{
	//Safe for concurrent reads during rendering only written in BuildBVH (single-threaded)
	static const Sphere* g_spheres = nullptr;

	// Thread-local context — visible to the callback without changing its signature
	thread_local const MaterialManager* g_matManager = nullptr;
	thread_local float3* g_transmittance = nullptr;

	//Called by tinybvh traversal for each primitive in a hit leaf
	inline bool SphereIntersectCB(tinybvh::Ray& bvhRay, const unsigned primIdx)
	{
		const Sphere& s = g_spheres[primIdx];

		//Standard sphere intersection against tinybvh ray
		const float cx = s.position.x - bvhRay.O.x;
		const float cy = s.position.y - bvhRay.O.y;
		const float cz = s.position.z - bvhRay.O.z;

		const float t = cx * bvhRay.D.x + cy * bvhRay.D.y + cz * bvhRay.D.z;
		const float qx = cx - t * bvhRay.D.x;
		const float qy = cy - t * bvhRay.D.y;
		const float qz = cz - t * bvhRay.D.z;
		const float p = qx * qx + qy * qy + qz * qz;
		const float r2 = s.radius * s.radius;

		if (p > r2) return false;

		const float sqrt_term = sqrtf(r2 - p);
		const float hit_t = t - sqrt_term;
		if (hit_t > 0.f && hit_t < bvhRay.hit.t)
		{
			if (g_matManager && g_transmittance)
			{
				const Material& mat = g_matManager->GetMaterial(s.GetMaterial());
				if (mat.transparency > 0.0f)
				{
					const float segmentLength = (t + sqrt_term) - hit_t;
					ApplyBeerLambert(*g_transmittance, mat.albedo, mat.transparency, segmentLength);
					return false; //Dont stop traversel
				}
			}

			bvhRay.hit.t = hit_t;
			bvhRay.hit.prim = primIdx; //Sphere index stored directly
			return true;
		}

		return false;
	}

	inline tinybvh::Ray ToTinyRay(const Ray& ray, const float dist)
	{
		tinybvh::Ray tRay{};
		tRay.O = tinybvh::bvhvec3(ray.O.x, ray.O.y, ray.O.z);
		tRay.D = tinybvh::bvhvec3(ray.D.x, ray.D.y, ray.D.z);
		tRay.rD = tinybvh::bvhvec3(ray.rD.x, ray.rD.y, ray.rD.z);
		tRay.hit.t = dist;
		return tRay;
	}

	struct PrimitiveManager::BVHStorage
	{
		tinybvh::BVH bvh{};
		tinybvh::bvhvec4 bvhData[MAX_SPHERES * 3]{}; //1 proxy triangle per sphere (3 vertices) enough for the BVH to know each sphere's AABB 
	};

	PrimitiveManager::PrimitiveManager() :
		spheres(),
		sphereCount(0),
		bvhStorage(new BVHStorage())
	{
		//Use real sphere intersection (called instead of triangle test)
		bvhStorage->bvh.customIntersect = SphereIntersectCB;
	}

	PrimitiveManager::~PrimitiveManager()
	{
		delete bvhStorage;
		bvhStorage = nullptr;
	}

	void PrimitiveManager::AddSphere(const Sphere& s)
	{
		if (sphereCount >= MAX_SPHERES) return;
		spheres[sphereCount++] = s;
	}
	void PrimitiveManager::RemoveSphere(uint index)
	{
		if (index >= sphereCount) return;
		for (uint i = index; i < sphereCount - 1; i++)
			spheres[i] = spheres[i + 1];
		sphereCount--;
	}

	void PrimitiveManager::Clear()
	{
		sphereCount = 0;
	}

	void PrimitiveManager::BuildBVH()
	{
		if (sphereCount == 0) return;

		//One triangle per sphere whose vertex AABB == sphere AABB.
		//v0 = min corner, v1 = (max.x, min.y, min.z), v2 = max corner.
		for (uint i = 0; i < sphereCount; i++)
		{
			float3 mn, mx;
			spheres[i].GetAABB(mn, mx);
			bvhStorage->bvhData[i * 3 + 0] = { mn.x, mn.y, mn.z, 0 };
			bvhStorage->bvhData[i * 3 + 1] = { mx.x, mn.y, mn.z, 0 };
			bvhStorage->bvhData[i * 3 + 2] = { mx.x, mx.y, mx.z, 0 };
		}

		//Build BVH over sphereCount (one triangle per sphere)
		bvhStorage->bvh.Build(bvhStorage->bvhData, sphereCount);

		//Set global pointers for the callbacks (read-only during rendering)
		g_spheres = spheres;
	}

	bool PrimitiveManager::Intersect(const Ray& ray, HitInfo& hit) const
	{
		if (sphereCount == 0) return false;

		tinybvh::Ray bvhRay = ToTinyRay(ray, hit.t);

		//BVH traversal calls SphereIntersectCB for each candidate
		bvhStorage->bvh.Intersect(bvhRay);

		if (bvhRay.hit.t >= 1e30f) return false;

		//Reconstruct HitInfo from the winning sphere
		const uint    idx = bvhRay.hit.prim;
		const Sphere& s = spheres[idx];

		hit.t = bvhRay.hit.t;
		const float3 I = { ray.O.x + hit.t * ray.D.x,
						   ray.O.y + hit.t * ray.D.y,
						   ray.O.z + hit.t * ray.D.z };
		hit.normal = normalize(I - s.position);
		hit.albedo = s.GetColor();
		hit.matIndex = s.GetMaterial();
		return true;
	}

	bool PrimitiveManager::IsOccluded(
		const Ray& ray, float maxDist,
		const MaterialManager& matManager,
		float3& transmittance) const
	{
		if (sphereCount == 0) return false;

		g_matManager = &matManager;
		g_transmittance = &transmittance;

		tinybvh::Ray bvhRay = ToTinyRay(ray, maxDist);
		bvhStorage->bvh.Intersect(bvhRay);

		//Clean up pointers
		g_matManager = nullptr;
		g_transmittance = nullptr;

		return bvhRay.hit.t < maxDist; //Hit something opaque
	}
}