#include "scene/lights/light_manager.h"

namespace Tmpl8
{
	LightManager::LightManager() :
		directionalLights(),
		pointLights(),
		spotLights(),
		directionalCount(0),
		pointCount(0),
		spotCount(0),
		lights(),
		totalCount(0)
	{
	}

	void LightManager::AddDirectionalLight(const DirectionalLight& light)
	{
		if (directionalCount >= MAX_DIR_LIGHTS || totalCount >= MAX_LIGHTS) return;
		directionalLights[directionalCount] = light;
		lights[totalCount++] = { LightType::DIRECTIONAL, static_cast<uint8_t>(directionalCount) };
		directionalCount++;
	}

	void LightManager::AddPointLight(const PointLight& light)
	{
		if (pointCount >= MAX_POINT_LIGHTS || totalCount >= MAX_LIGHTS) return;
		pointLights[pointCount] = light;
		lights[totalCount++] = { LightType::POINT, static_cast<uint8_t>(pointCount) };
		pointCount++;
	}

	void LightManager::AddSpotLight(const SpotLight& light)
	{
		if (spotCount >= MAX_SPOT_LIGHTS || totalCount >= MAX_LIGHTS) return;
		spotLights[spotCount] = light;
		lights[totalCount++] = { LightType::SPOT, static_cast<uint8_t>(spotCount) };
		spotCount++;
	}

	void LightManager::RemoveLight(uint index)
	{
		if (index >= totalCount) return;
		for (uint i = index; i < totalCount - 1; i++)
			lights[i] = lights[i + 1];
		totalCount--;
	}

	void LightManager::GatherSamples(const float3& hitPos, LightSample* out, uint& count, bool deterministic) const
	{
		count = 0;
		for (uint i = 0; i < totalCount; i++)
		{
			if (!lights[i].enabled) continue;

			switch (lights[i].type)
			{
			case LightType::DIRECTIONAL:
				out[count] = directionalLights[lights[i].index].Sample(deterministic);
				count++;
				break;
			case LightType::POINT:
				out[count] = pointLights[lights[i].index].Sample(hitPos, deterministic);
				count++;
				break;
			case LightType::SPOT:
			{
				LightSample s = spotLights[lights[i].index].Sample(hitPos, deterministic);
				if (s.valid) { out[count] = s; count++; }
				break;
			}

			default: break;
			}
		}
	}

	LightSample LightManager::GetSample(uint i, const float3& hitPos, bool deterministic) const
	{
		if (i >= totalCount || !lights[i].enabled) return LightSample{ false };

		switch (lights[i].type)
		{
		case LightType::DIRECTIONAL:
			return directionalLights[lights[i].index].Sample(deterministic);
		case LightType::POINT:
			return pointLights[lights[i].index].Sample(hitPos, deterministic);
		case LightType::SPOT:
			return spotLights[lights[i].index].Sample(hitPos, deterministic);
		default:
			return LightSample{ false };
		}
	}

	void LightManager::SetPosition(uint index, const float3& pos)
	{
		if (index >= MAX_LIGHTS) return;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL: //No position
			break;
		case LightType::POINT:
			pointLights[lights[index].index].SetPosition(pos);
			break;
		case LightType::SPOT:
			spotLights[lights[index].index].SetPosition(pos);
			break;

		default: break;
		}
	}

	void LightManager::SetDirection(uint index, const float3& dir)
	{
		if (index >= MAX_LIGHTS) return;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL:
			directionalLights[lights[index].index].SetDirection(dir);
			break;
		case LightType::POINT: //No direction
			break;
		case LightType::SPOT:
			spotLights[lights[index].index].SetDirection(dir);
			break;

		default: break;
		}
	}

	void LightManager::SetColor(uint index, const float3& c)
	{
		if (index >= MAX_LIGHTS) return;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL:
			directionalLights[lights[index].index].SetColor(c);
			break;
		case LightType::POINT:
			pointLights[lights[index].index].SetColor(c);
			break;
		case LightType::SPOT:
			spotLights[lights[index].index].SetColor(c);
			break;

		default: break;
		}
	}

	void LightManager::SetIntensity(uint index, float i)
	{
		if (index >= MAX_LIGHTS) return;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL:
			directionalLights[lights[index].index].SetIntensity(i);
			break;
		case LightType::POINT:
			pointLights[lights[index].index].SetIntensity(i);
			break;
		case LightType::SPOT:
			spotLights[lights[index].index].SetIntensity(i);
			break;

		default: break;
		}
	}

	void LightManager::SetAngle(uint index, float angle)
	{
		if (index >= MAX_LIGHTS) return;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL: //No angle
			break;
		case LightType::POINT: //No angle
			break;
		case LightType::SPOT:
			spotLights[lights[index].index].SetAngle(angle);
			break;

		default: break;
		}
	}

	void LightManager::SetSoftBandRatio(uint index, float softband)
	{
		if (index >= MAX_LIGHTS) return;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL: //No softband
			break;
		case LightType::POINT: //No softband
			break;
		case LightType::SPOT:
			spotLights[lights[index].index].SetSoftBandRatio(softband);
			break;

		default: break;
		}
	}

	LightType LightManager::GetType(uint index) const
	{
		if (index >= MAX_LIGHTS) return LightType::DIRECTIONAL;
		return lights[index].type;
	}

	float3 LightManager::GetPosition(uint index) const
	{
		if (index >= MAX_LIGHTS) return float3(0.0f);

		float3 position = float3(0.0f);

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL: //No position
			break;
		case LightType::POINT:
			position = pointLights[lights[index].index].GetPosition();
			break;
		case LightType::SPOT:
			position = spotLights[lights[index].index].GetPosition();
			break;

		default: break;
		}

		return position;
	}

	float3 LightManager::GetDirection(uint index) const
	{
		if (index >= MAX_LIGHTS) return float3(0.0f);

		float3 direction = float3(0.0f);

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL:
			direction = directionalLights[lights[index].index].GetDirection();
			break;
		case LightType::POINT: //No direction
			break;
		case LightType::SPOT:
			direction = spotLights[lights[index].index].GetDirection();
			break;

		default: break;
		}

		return direction;
	}

	float3 LightManager::GetColor(uint index) const
	{
		if (index >= MAX_LIGHTS) return float3(0.0f);

		float3 color = float3(0.0f);

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL:
			color = directionalLights[lights[index].index].GetColor();
			break;
		case LightType::POINT:
			color = pointLights[lights[index].index].GetColor();
			break;
		case LightType::SPOT:
			color = spotLights[lights[index].index].GetColor();
			break;

		default: break;
		}

		return color;
	}

	float LightManager::GetIntensity(uint index) const
	{
		if (index >= MAX_LIGHTS) return 0.0f;

		float intensity = 0.0f;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL:
			intensity = directionalLights[lights[index].index].GetIntensity();
			break;
		case LightType::POINT:
			intensity = pointLights[lights[index].index].GetIntensity();
			break;
		case LightType::SPOT:
			intensity = spotLights[lights[index].index].GetIntensity();
			break;

		default: break;
		}

		return intensity;
	}

	float LightManager::GetAngle(uint index) const
	{
		if (index >= MAX_LIGHTS) return 0.0f;

		float angle = 0.0f;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL: //No angle
			break;
		case LightType::POINT: //No angle
			break;
		case LightType::SPOT:
			angle = spotLights[lights[index].index].GetAngle();
			break;

		default: break;
		}

		return angle;
	}

	float LightManager::GetSoftBandRatio(uint index) const
	{
		if (index >= MAX_LIGHTS) return 0.0f;

		float softband = 0.0f;

		switch (lights[index].type)
		{
		case LightType::DIRECTIONAL: //No softband
			break;
		case LightType::POINT: //No softband
			break;
		case LightType::SPOT:
			softband = spotLights[lights[index].index].GetSoftBandRatio();
			break;

		default: break;
		}

		return softband;
	}
}