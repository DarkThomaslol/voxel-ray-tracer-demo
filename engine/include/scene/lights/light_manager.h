#pragma once
#include "template.h"
#include "directional_light.h"
#include "point_light.h"
#include "spot_light.h"
#include "light_sample.h"

namespace Tmpl8
{
	enum class LightType : uint8_t
	{
		DIRECTIONAL = 1,
		POINT = 2,
		SPOT = 3
	};

	struct LightIndex
	{
		LightType type;
		uint8_t index;
		bool enabled = true;
	};

	class LightManager
	{
	public:
		static constexpr uint MAX_LIGHTS = 256;
		static constexpr uint MAX_DIR_LIGHTS = 16;
		static constexpr uint MAX_POINT_LIGHTS = 128;
		static constexpr uint MAX_SPOT_LIGHTS = 112;

		LightManager();
		~LightManager() = default;

		//Add lights
		void AddDirectionalLight(const DirectionalLight& light);
		void AddPointLight(const PointLight& light);
		void AddSpotLight(const SpotLight& light);

		//Get lights
		DirectionalLight GetDirectionalLight(uint index) const { return directionalLights[index]; }
		PointLight GetPointLight(uint index) const { return pointLights[index]; }
		SpotLight GetSpotLight(uint index) const { return spotLights[index]; }
		
		void RemoveLight(uint index);

		//Gather all the samples of every light
		void GatherSamples(const float3& hitPos, LightSample* out, uint& count, bool deterministic = false) const;
		//Get single sample
		LightSample GetSample(uint index, const float3& hitPos, bool deterministic = false) const;

		//Setters
		void SetPosition(uint index, const float3& pos);
		void SetDirection(uint index, const float3& dir);
		void SetColor(uint index, const float3& c);
		void SetIntensity(uint index, float i);
		void SetAngle(uint index, float angle);
		void SetSoftBandRatio(uint index, float softband);

		//Getters
		LightType GetType(uint index) const;
		float3 GetPosition(uint index) const;
		float3 GetDirection(uint index) const;
		float3 GetColor(uint index) const;
		float GetIntensity(uint index) const;
		float GetAngle(uint index) const;
		float GetSoftBandRatio(uint index) const;

		const uint GetCount() const { return totalCount; }
		void Clear() { directionalCount = 0; pointCount = 0; spotCount = 0; totalCount = 0; }

		void Toggle(uint index) { lights[index].enabled = !lights[index].enabled; }
		void SetEnabled(uint index, bool e) { lights[index].enabled = e; }
		bool GetEnabled(uint index) const { return lights[index].enabled; }

	private:
		DirectionalLight directionalLights[MAX_DIR_LIGHTS];
		PointLight pointLights[MAX_POINT_LIGHTS];
		SpotLight spotLights[MAX_SPOT_LIGHTS];

		uint directionalCount, pointCount, spotCount;

		//Global ordered list
		LightIndex lights[MAX_LIGHTS];
		uint totalCount;
	};
}