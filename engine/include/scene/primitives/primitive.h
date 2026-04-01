#pragma once
#include "core/ray.h"
#include "core/hit_info.h"
#include "tmpl8math.h"

namespace Tmpl8
{
	class Primitive
	{
	public:
		virtual ~Primitive() = default;

		//Helpers (is similar to voxel data packing)
		void SetColor(const float3& c) { data = (data & 0xFF000000) | (RGBF32_to_RGB8(c) & 0x00FFFFFF); }
		float3 GetColor() const { return RGB8_to_RGBF32(data & 0x00FFFFFF); }
		void SetMaterial(uint8_t idx) { data = (data & 0x00FFFFFF) | ((uint32_t)idx << 24); }
		uint8_t GetMaterial() const { return (uint8_t)(data >> 24); }

		//Returns false if no hit or hit is further then ray.t
		virtual bool Intersect(const Ray& ray, HitInfo& hit) const = 0;

		//For BVH construction returns an AABB as min/max corners
		virtual void GetAABB(float3& outMin, float3& outMax) const = 0;

		uint32_t data = 0x00ffffff; //No material index, color white
	};
}