#pragma once
#include "tmpl8math.h"
#include "scene/lights/light_sample.h"

namespace Tmpl8
{
	class SpotLight
	{
	public:
		explicit SpotLight(
			const float3 pos = { 0 },
			const float3 dir = { 0 },
			const float3 col = { 1 },
			const float i = 1.0f,
			const float a = 20.0f,
			const float ratio = 0.2f,
			const float s = 0.1f
		) :
			position(pos),
			direction(normalize(dir)),
			color(col),
			intensity(i),
			angle(a),
			softBandRatio(clamp(ratio, 0.0f, 1.0f)),
			softness(s)
		{
			UpdateConeValues();
		}

		~SpotLight() = default;

		//Getters
		float3 GetPosition() const { return position; }
		float3 GetDirection() const { return direction; }
		float3 GetColor() const { return color; }
		float GetIntensity() const { return intensity; }
		float GetAngle() const { return angle; }
		float GetSoftBandRatio() const { return softBandRatio; }
		float GetInnerCone() const { return innerCone; }
		float GetOuterCone() const { return outerCone; }
		float GetSoftness() const { return softness; }

		//Setters
		void SetPosition(const float3 pos) { position = pos; }
		void SetDirection(const float3 dir) { direction = dir; }
		void SetColor(const float3 col) { color = col; }
		void SetIntensity(const float i) { intensity = i; }
		void SetAngle(const float a) { angle = clamp(a, 0.0f, 180.0f); UpdateConeValues(); }
		void SetSoftBandRatio(const float ratio) { softBandRatio = clamp(ratio, 0.0f, 1.0f); UpdateConeValues(); }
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
			float alignment = 0.0f;
			if (!IsInSpotlightCone(alignment, I))
			{
				LightSample s;
				s.valid = false;
				return s;
			}

			LightSample s;
			const float3 toLight = (deterministic ? position : GetRandomPoint()) - I;
			s.distance = length(toLight);
			s.direction = toLight / s.distance;

			const float coneFalloff = smoothstep(outerCone, innerCone, alignment);
			const float distanceFalloff = 1.0f / (s.distance * s.distance);
			s.radiance = color * intensity * distanceFalloff * coneFalloff;
			return s;
		}

	private:
		float3 position;
		float3 direction;
		float3 color;
		float intensity;
		float angle;
		float softBandRatio;
		float softness;

		float innerCone;
		float outerCone;

		void UpdateConeValues()
		{
			const float angleRadians = angle * (PI / 180.0f);
			outerCone = cos(angleRadians);

			const float softBand = angleRadians * softBandRatio;
			const float inner = angleRadians - softBand;
			innerCone = cos(inner);
		}

		__forceinline bool IsInSpotlightCone(float& alignment, const float3& intersection) const
		{
			float3 L = position - intersection;
			L = normalize(L);
			alignment = dot(L, normalize(direction));
			return alignment >= outerCone;
		}
	};
}