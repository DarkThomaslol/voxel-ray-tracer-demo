#pragma once
#include "scene/primitives/primitive.h"
#include "scene/primitives/sphere.h"
#include "scene/primitives/triangle.h"
#include "rendering/materials/material_manager.h"
#include "core/hit_info.h"

namespace Tmpl8
{
	class PrimitiveManager
	{
	public:
		static constexpr uint MAX_SPHERES = 4096;

		PrimitiveManager();
		~PrimitiveManager();

		//Spheres
		void AddSphere(const Sphere& s);
		Sphere& GetSphere(uint index) { return spheres[index]; }
		void RemoveSphere(uint index);
		uint GetSphereCount() const { return sphereCount; }

		//Clears the counters
		void Clear();

		//Rebuilds everything
		void BuildBVH();

		//Returns true and fills HitInfo if anything was hit
		bool Intersect(const Ray& ray, HitInfo& hit) const;
		
		bool IsOccluded(
			const Ray& ray, float maxDist,
			const MaterialManager& matManager,
			float3& transmittance) const;

	private:
		Sphere spheres[MAX_SPHERES];
		uint sphereCount;

		//BVH data hidden behind a plain byte buffer
		struct BVHStorage;
		BVHStorage* bvhStorage;
	};
}