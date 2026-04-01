#include "rendering/reprojector.h"  // (use your actual path)
#include "tmpl8math.h"    // for SCRWIDTH, SCRHEIGHT, float3, etc.

namespace Tmpl8
{
	void Reprojector::Init()
	{
		currentSamples = new float3[SCRWIDTH * SCRHEIGHT]{};
		historySamples = new float3[SCRWIDTH * SCRHEIGHT]{};
		newSamples = new float3[SCRWIDTH * SCRHEIGHT]{};
		hitPositions = new float3[SCRWIDTH * SCRHEIGHT]{};
	}

	Reprojector::~Reprojector()
	{
		delete[] currentSamples;
		delete[] historySamples;
		delete[] newSamples;
		delete[] hitPositions;
	}

	void Reprojector::Update(bool cameraMoved)
	{
		seededAccumulator = false;

		// When the camera just stopped moving, seed the accumulator
		// with the last reprojected frame so convergence starts from
		// a good base instead of a blank slate.
		if (!cameraMoved && wasCameraMoving)
			seededAccumulator = true;  // DemoRenderer will copy currentSamples into its accumulator

		wasCameraMoving = cameraMoved;

		if (cameraMoved)
			swap(historySamples, currentSamples);
	}

	// Project a world-space point onto the screen using camera params.
	// Returns pixel coords, or (-1,-1) if behind camera / out of bounds.
	float2 Reprojector::ProjectToScreen(
		const float3& worldPos,
		const float3& camPos,
		const float3& topLeft,
		const float3& topRight,
		const float3& bottomLeft) const
	{
		const float3 right = topRight - topLeft;
		const float3 down = bottomLeft - topLeft;
		const float3 planeNormal = normalize(cross(right, down));

		const float3 toPoint = worldPos - camPos;
		const float denom = dot(toPoint, planeNormal);

		// Behind the camera or parallel
		if (fabsf(denom) < 1e-8f)
			return float2(-1.0f, -1.0f);

		// Find where the ray from camPos through worldPos hits the screen plane
		const float t = dot(topLeft - camPos, planeNormal) / denom;

		// Point is behind camera
		if (t < 0.0f)
			return float2(-1.0f, -1.0f);

		const float3 screenPoint = camPos + t * toPoint;
		const float3 offset = screenPoint - topLeft;

		// Solve for (u, v) in: offset = u * right + v * down
		const float u = dot(offset, right) / dot(right, right);
		const float v = dot(offset, down) / dot(down, down);

		return float2(u * SCRWIDTH, v * SCRHEIGHT);
	}

	float3 Reprojector::ClampToNeighborhood(int idx, const float3& historySample) const
	{
		const int x = idx % SCRWIDTH;
		const int y = idx / SCRWIDTH;

		float3 colorAvg = newSamples[idx];
		float3 colorVar = newSamples[idx] * newSamples[idx];

		for (int dy = -1; dy <= 1; dy++)
			for (int dx = -1; dx <= 1; dx++)
			{
				if (dx == 0 && dy == 0) continue;
				const int nx = clamp(x + dx, 0, SCRWIDTH - 1);
				const int ny = clamp(y + dy, 0, SCRHEIGHT - 1);
				const float3 s = newSamples[nx + ny * SCRWIDTH];
				colorAvg += s;
				colorVar += s * s;
			}

		colorAvg *= (1.0f / 9.0f);
		colorVar *= (1.0f / 9.0f);

		const float3 variance = colorVar - colorAvg * colorAvg;
		const float3 sigma = float3(
			sqrtf(fmaxf(0.0f, variance.x)),
			sqrtf(fmaxf(0.0f, variance.y)),
			sqrtf(fmaxf(0.0f, variance.z))
		);
		const float3 colorMin = colorAvg - sigmaScale * sigma;
		const float3 colorMax = colorAvg + sigmaScale * sigma;

		return clamp(historySample, colorMin, colorMax);
	}

	float3 Reprojector::GetHistorySample(int idx, const Camera& camera) const
	{
		const float3 hitPoint = hitPositions[idx];

		// Sentinel: no hit this frame
		if (hitPoint.x >= LARGE_FLOAT * 0.5f)
			return float3(-1.0f);

		// Reproject hit point to previous frame's screen space
		const float2 prevScreen = ProjectToScreen(
			hitPoint,
			camera.prevCamPos,
			camera.prevTopLeft,
			camera.prevTopRight,
			camera.prevBottomLeft
		);

		// Out of bounds check
		if (prevScreen.x < 0 || prevScreen.x >= SCRWIDTH - bilerpMargin
			|| prevScreen.y < 0 || prevScreen.y >= SCRHEIGHT - bilerpMargin)
			return float3(-1.0f);

		// Bilinear interpolation
		const int ix = (int)prevScreen.x;
		const int iy = (int)prevScreen.y;
		const int a = ix + iy * SCRWIDTH;

		const float fx = prevScreen.x - ix;
		const float fy = prevScreen.y - iy;
		const float w0 = (1 - fx) * (1 - fy);
		const float w1 = fx * (1 - fy);
		const float w2 = (1 - fx) * fy;
		const float w3 = fx * fy;

		float3 historySample =
			historySamples[a] * w0 +
			historySamples[a + 1] * w1 +
			historySamples[a + SCRWIDTH] * w2 +
			historySamples[a + SCRWIDTH + 1] * w3;

		return ClampToNeighborhood(idx, historySample);
	}

	float3 Reprojector::Blend(int idx, const Camera& camera) const
	{
		const float3 newSample = newSamples[idx];
		const float3 historySample = GetHistorySample(idx, camera);

		float3 pixel;
		if (historySample.x < 0)
			pixel = newSample;  // no valid history -> use raw sample
		else
			pixel = weight * historySample + (1.0f - weight) * newSample;

		currentSamples[idx] = pixel;
		return pixel;
	}
}