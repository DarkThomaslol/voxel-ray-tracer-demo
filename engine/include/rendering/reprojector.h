#pragma once
#include "rendering/camera.h"

/* AI generated the code below, with inspiration from Niels */

namespace Tmpl8
{
	class Reprojector
	{
	public:
		void Init();
		~Reprojector();

		// Call BEFORE tracing the new frame. Handles history swap and
		// seeding the accumulator when the camera stops moving.
		void Update(bool cameraMoved);

		// After tracing, blend current sample with reprojected history.
		// Returns the final pixel color for this index.
		float3 Blend(int idx, const Camera& camera) const;

		// When the camera is still, store the accumulator result so
		// history stays up-to-date for when the camera moves again.
		void Store(int idx, const float3& pixel) { currentSamples[idx] = pixel; }

		// Written by the tracer each frame:
		float3* newSamples = nullptr;  // raw traced color per pixel
		float3* hitPositions = nullptr;  // world-space hit point (or LARGE_FLOAT sentinel)

		// Flag: did the accumulator get seeded from reprojection this frame?
		// DemoRenderer checks this to know whether to skip its own accumulation.
		bool seededAccumulator = false;

		// Reprojected frame to seed into the accumulator when camera stops
		float3* currentSamples = nullptr;

	private:
		float2 ProjectToScreen(const float3& worldPos,
			const float3& camPos,
			const float3& topLeft,
			const float3& topRight,
			const float3& bottomLeft) const;

		float3 GetHistorySample(int idx, const Camera& camera) const;
		float3 ClampToNeighborhood(int idx, const float3& historySample) const;

		float3* historySamples = nullptr;
		bool wasCameraMoving = false;

		// Tuning parameters
		float weight = 0.95f;                        // blend weight for history
		static constexpr int bilerpMargin = 2;       // border margin for bilinear fetch
		static constexpr float sigmaScale = 0.75f;   // neighborhood clamping tightness
	};
}