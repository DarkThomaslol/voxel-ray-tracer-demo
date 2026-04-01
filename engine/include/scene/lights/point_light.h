#pragma once
#include "tmpl8math.h"
#include "scene/lights/light_sample.h"

namespace Tmpl8
{
	class PointLight
	{
	public:
		explicit PointLight(
			const float3 pos = { 0 },
			const float3 col = { 1 },
			const float i = 1.0f,
			const float s = 0.1f
		) : 
			position(pos), 
			color(col), 
			intensity(i),
			softness(s)
		{ }

		~PointLight() = default;

		//Getters
		float3 GetPosition() const { return position; }
		float3 GetColor() const { return color; }
		float GetIntensity() const { return intensity; }
		float GetSoftness() const { return softness; }

		//Setters
		void SetPosition(const float3 pos) { position = pos; }
		void SetColor(const float3 col) { color = col; }
		void SetIntensity(const float i) { intensity = i; }
		void SetSoftness(const float s) { softness = s; }

		float3 GetRandomPoint() const
		{
			if (softness <= 0.0f) return position;

			float3 offset;
			do {
				offset = float3(
					RandomFloat() * 2.0f - 1.0f,
					RandomFloat() * 2.0f - 1.0f,
					RandomFloat() * 2.0f - 1.0f
				);
			} while (length(offset) > 1.0f);

			return position + offset * softness;
		}

		LightSample Sample(const float3& I, bool deterministic = false) const
		{
			LightSample s;
			const float3 toLight = (deterministic ? position : GetRandomPoint()) - I;
			s.distance = length(toLight);
			s.direction = toLight / s.distance;

			const float falloff = 1.0f / (s.distance * s.distance);
			s.radiance = color * intensity * falloff;
			return s;
		}

	private:
		float3 position;
		float3 color;
		float intensity;
		float softness;
	};
}