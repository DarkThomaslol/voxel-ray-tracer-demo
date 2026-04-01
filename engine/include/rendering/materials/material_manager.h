#pragma once
#include "template.h"
#include "material.h"

namespace Tmpl8
{
	class MaterialManager
	{
	public:
		static constexpr uint MAX_MATERIALS = 256;

		MaterialManager();
		~MaterialManager() = default;

		//Add material (full control)
		void AddMaterial(
			const float3& albedo, 
			float roughness, 
			float anisotropy,
			float metallic, 
			float transparency, 
			float ior,
			const float3& customF0 = float3(-1));

		//Add material from struct
		void AddMaterial(const Material& mat);

		//Getters
		Material GetMaterial(uint index) const { return materials[index]; }
		float3 GetAlbedo(uint index) const { return materials[index].albedo; }
		float3 GetF0(uint index) const { return materials[index].F0; }
		float GetRoughness(uint index) const { return materials[index].roughness; }
		float GetAnisotropy(uint index) const { return materials[index].anisotropy; }
		float GetMetallic(uint index) const { return materials[index].metallic; }
		float GetTransparency(uint index) const { return materials[index].transparency; }
		float GetIOR(uint index) const { return materials[index].ior; }
		uint GetMaterialCount() const { return currentAmount; }

		//Setters
		void SetAlbedo(uint index, const float3& albedo);
		void SetF0(uint index, const float3& customF0);
		void SetRoughness(uint index, float roughness);
		void SetAnisotropy(uint index, float anisotropy);
		void SetMetallic(uint index, float metallic);
		void SetTransparency(uint index, float transparency);
		void SetIOR(uint index, float ior);

		//Update entire material
		void UpdateMaterial(uint index, const Material& newMat);

		void Clear() { currentAmount = 1; }
		void RemoveMaterial(uint index);

	private:
		Material materials[MAX_MATERIALS];
		uint currentAmount;
	};
}