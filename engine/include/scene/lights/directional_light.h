#pragma once
#include "tmpl8math.h"
#include "scene/lights/light_sample.h"

namespace Tmpl8
{
	class DirectionalLight
	{
	public:
		explicit DirectionalLight(
			const float3 dir = { 0 },
			const float3 col = { 1 },
			const float i = 1.0f,
			const float s = 0.1f
		) : 
			direction(dir), 
			color(col),
			intensity(i),
			softness(s)
		{ }

		~DirectionalLight() = default;

		//Getters
		float3 GetDirection() const { return direction; }
		float3 GetColor() const { return color; }
		float GetIntensity() const { return intensity; }
		float GetSoftness() const { return softness; }

		//Setters
		void SetDirection(const float3 dir) { direction = dir; }
		void SetColor(const float3 col) { color = col; }
		void SetIntensity(const float i) { intensity = i; }
		void SetSoftness(const float s) { softness = s; }

		float3 GetRandomDirection() const
		{
			const float3 up = abs(direction.y) < 0.9f ? float3(0, 1, 0) : float3(1, 0, 0);
			const float3 tangent = normalize(cross(direction, up));
			const float3 bitangent = cross(direction, tangent);

			const float angle = RandomFloat() * 2.0f * PI;
			const float radius = RandomFloat() * tan(softness);

			const float3 offset = tangent * (radius * cos(angle)) + bitangent * (radius * sin(angle));

			return normalize(direction + offset);
		}

		LightSample Sample(bool deterministic = false) const
		{
			LightSample s;
			s.direction = deterministic ? -direction : -GetRandomDirection();
			s.radiance = color * intensity;
			s.distance = 1e34f; //directional = infinite distance
			return s;
		}

	private:
		float3 direction;
		float3 color;
		float intensity;
		float softness;
	};
}