#include "rendering/materials/material_manager.h"

namespace Tmpl8
{
	MaterialManager::MaterialManager() :
		materials(),
		currentAmount(1) //0 is reserved
	{
	}

	void MaterialManager::AddMaterial(
		const float3& albedo, 
		float roughness, 
		float anisotropy,
		float metallic,
		float transparency, 
		float ior,
		const float3& customF0)
	{
		if (currentAmount >= MAX_MATERIALS) return;

		Material newMat;
		newMat.albedo = albedo;
		newMat.roughness = roughness;
		newMat.anisotropy = anisotropy;
		newMat.metallic = metallic;
		newMat.transparency = transparency;
		newMat.ior = ior;
		newMat.F0 = customF0;

		UpdateMaterial(currentAmount, newMat);
		currentAmount++;
	}

	void MaterialManager::AddMaterial(const Material& mat)
	{
		if (currentAmount >= MAX_MATERIALS) return;
		UpdateMaterial(currentAmount, mat);
		currentAmount++;
	}

	//Setters
	void MaterialManager::SetAlbedo(uint index, const float3& albedo)
	{
		if (index >= MAX_MATERIALS) return;
		materials[index].albedo = albedo;

		//Recompute F0 if non-metal
		if (materials[index].metallic < 0.5f && materials[index].F0.x < 0.5f) {
			materials[index].F0 = lerp(float3(0.04f), albedo, materials[index].metallic);
		}
	}

	void MaterialManager::SetF0(uint index, const float3& customF0)
	{
		if (index >= MAX_MATERIALS) return;
		materials[index].F0 = customF0;
	}

	void MaterialManager::SetRoughness(uint index, float roughness)
	{
		if (index >= MAX_MATERIALS) return;
		materials[index].roughness = clamp(roughness, 0.001f, 1.0f);
	}

	void MaterialManager::SetAnisotropy(uint index, float anisotropy)
	{
		if (index >= MAX_MATERIALS) return;
		materials[index].anisotropy = clamp(anisotropy, -1.0f, 1.0f);
	}

	void MaterialManager::SetMetallic(uint index, float metallic)
	{
		if (index >= MAX_MATERIALS) return;
		materials[index].metallic = clamp(metallic, 0.0f, 1.0f);

		//Recompute F0
		if (materials[index].F0.x < 0.5f) {
			materials[index].F0 = lerp(float3(0.04f), materials[index].albedo, metallic);
		}
	}

	void MaterialManager::SetTransparency(uint index, float transparency)
	{
		if (index >= MAX_MATERIALS) return;
		materials[index].transparency = clamp(transparency, 0.0f, 1.0f);
	}

	void MaterialManager::SetIOR(uint index, float ior)
	{
		if (index >= MAX_MATERIALS) return;
		materials[index].ior = clamp(ior, 1.0f, 3.0f);
	}

	void MaterialManager::UpdateMaterial(uint index, const Material& newMat)
	{
		if (index >= MAX_MATERIALS) return;

		materials[index] = newMat;

		//Clamp to safe ranges
		materials[index].roughness = clamp(materials[index].roughness, 0.001f, 1.0f);
		materials[index].anisotropy = clamp(materials[index].anisotropy, -1.0f, 1.0f);
		materials[index].metallic = clamp(materials[index].metallic, 0.0f, 1.0f);
		materials[index].transparency = clamp(materials[index].transparency, 0.0f, 1.0f);
		materials[index].ior = clamp(materials[index].ior, 1.0f, 3.0f);

		//Recompute F0 if not using custom metal F0
		if (materials[index].F0.x < 0.0f)
		{
			float3 dielectric_F0 = float3(0.04f);
			materials[index].F0 = lerp(dielectric_F0, materials[index].albedo, materials[index].metallic);
		}
	}

	void MaterialManager::RemoveMaterial(uint index)
	{
		if (index == 0) return;
		if (index >= currentAmount) return;
		for (uint i = index; i < currentAmount - 1; i++)
			materials[i] = materials[i + 1];
		currentAmount--;
	}
}
