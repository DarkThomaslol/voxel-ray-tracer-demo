#pragma once
#include "tmpl8math.h"
#include "scene/scene.h"

/* All the functions and ideas were created by me but the functionality is mostly AI, ain't nobody got time to cook this within a week */

namespace Tmpl8::Demo
{
	inline void SetCameraLookAt(Camera& camera, const float3& position, const float3& target)
	{
		camera.camPos = position;
		camera.camTarget = target;
	}

	inline float3 GetDirectionTo(const float3& from, const float3& to)
	{
		return -normalize(to - from);
	}

	inline void EmptyScene(Scene& scene)
	{
		for (uint x = 0; x < WORLDSIZE; x++)
			for (uint y = 0; y < WORLDSIZE; y++)
				for (uint z = 0; z < WORLDSIZE; z++)
				{
					scene.Set(x, y, z, 0x00);
				}
	}

	inline void BuildSceneCheckerboard(Scene& scene, float currentTime, float start, float end,
		uint8_t mat1 = 1, uint8_t mat2 = 2, int tileSize = 8, int height = 5)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const int S = WORLDSIZE;
		const float cx = S * 0.5f;
		const float cz = S * 0.5f;
		const float maxRadius = sqrtf(cx * cx + cz * cz);

		const float radius = t * maxRadius;

		for (int z = 1; z < S - 1; z++)
		{
			const float dz = (float)z - cz;

			for (int x = 1; x < S - 1; x++)
			{
				const float dx = (float)x - cx;
				const float dist = sqrtf(dx * dx + dz * dz);

				if (dist > radius) continue;

				const uint8_t mat = ((x / tileSize + z / tileSize) & 1) ? mat1 : mat2;
				for (int y = 0; y < height; y++)
					scene.Set(x, y, z, mat);
			}
		}
	}

	inline void BuildSceneBox(Scene& scene, uint8_t matIdx)
	{
		for (uint x = 0; x < WORLDSIZE; x++)
			for (uint y = 0; y < WORLDSIZE; y++)
				for (uint z = 0; z < WORLDSIZE; z++)
				{
					if (x < 5 || x > WORLDSIZE - 5 ||
						y < 5 || y > WORLDSIZE - 5 ||
						z < 5 || z > WORLDSIZE - 5)
						scene.Set(x, y, z, matIdx);
					else
						scene.Set(x, y, z, 0x00);
				}
	}

	//Build scene cube with water droplet and ripple effect
	inline void BuildSceneCube(Scene& scene,
		float currentTime, float start, float end,
		LightManager& lightManager, uint lightIdx)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const float centerX = WORLDSIZE * 0.5f;
		const float centerZ = WORLDSIZE * 0.5f;
		const float maxRadius = sqrtf(centerX * centerX + centerZ * centerZ);
		const float invMaxRadius = 1.0f / maxRadius;
		const int maxHeight = WORLDSIZE - 3;
		const float invNumWaves = 1.0f / 7.0f;

		const int numWaves = 7;
		const float waveSlice = 0.9f * invNumWaves;
		const float waveSpeedScale = 1.0f / waveSlice;

		const float snapStart = 0.90f;
		const float fillStart = 0.95f;
		const float invFillRange = 1.0f / (1.0f - fillStart);
		const float invSnapRange = 1.0f / (fillStart - snapStart);

		// Precompute per-wave values
		float waveStarts[7], waveFronts[7];
		int activeWaves = 0;
		for (int w = 0; w < numWaves; w++)
		{
			waveStarts[w] = (float)w * waveSlice;
			const float waveAge = t - waveStarts[w];
			if (waveAge <= 0.0f) break;
			waveFronts[w] = fminf(waveAge * waveSpeedScale, 1.2f);
			activeWaves = w + 1;
		}

		if (activeWaves == 0 && t < fillStart) return;

		const float waveContrib = invNumWaves * maxHeight;

		// Precompute fill/snap values
		const bool doSnap = t > snapStart;
		const float snapBlendRaw = doSnap ? clamp((t - snapStart) * invSnapRange, 0.0f, 1.0f) : 0.0f;
		const float fillBlend = clamp((t - fillStart) * invFillRange, 0.0f, 1.0f);
		const float invMaxHeight = 1.0f / (float)maxHeight;

		for (int z = 1; z < WORLDSIZE - 1; z++)
		{
			const float dz = (float)z - centerZ;
			const float dz2 = dz * dz;

			for (int x = 1; x < WORLDSIZE - 1; x++)
			{
				const float dx = (float)x - centerX;
				const float dist = sqrtf(dx * dx + dz2);
				const float normalizedDist = dist * invMaxRadius;

				float totalHeight = 0.0f;
				bool reached = false;

				// Single pass — compute height and reachability together
				for (int w = 0; w < activeWaves; w++)
				{
					const float behindWave = waveFronts[w] - normalizedDist;
					if (behindWave < 0.0f) continue;

					reached = true;
					const float settle = 1.0f - expf(-behindWave * 15.0f);
					const float bump = expf(-behindWave * behindWave * 200.0f) * waveContrib * 0.4f;
					totalHeight += waveContrib * settle + bump;
				}

				if (!reached && t < fillStart) continue;

				if (doSnap)
					totalHeight += snapBlendRaw * (maxHeight - totalHeight);

				const float growT = totalHeight * invMaxHeight;
				const float dampening = (1.0f - growT) * (1.0f - fillBlend);
				const float rippleStrength = dampening * maxHeight * 0.08f;

				const float wave1 = sinf(dist * 0.8f - t * 12.0f) * 0.5f;
				const float wave2 = sinf(dist * 1.3f - t * 8.0f) * 0.3f;
				const float wave3 = sinf(dist * 2.1f - t * 15.0f) * 0.2f;
				const float ripple = rippleStrength * (wave1 + wave2 + wave3);

				const float combined = totalHeight + ripple;
				const float finalHeight = combined + fillBlend * (maxHeight - combined);

				const int height = clamp((int)finalHeight, 1, maxHeight);

				for (int y = 1; y < height + 1; y++)
					scene.Set(x, y, z, 1);

				for (int y = height + 1; y < maxHeight + 1; y++)
					scene.Set(x, y, z, 0);
			}
		}

		// --- Droplets ---
		const int cx = WORLDSIZE / 2;
		const int cz = WORLDSIZE / 2;
		const float fallDurationT = waveSlice * 0.3f;
		const float invFallDur = 1.0f / fallDurationT;
		const int dropRadius = 2;
		const int dropRadius2 = dropRadius * dropRadius;
		const int dropHeight = 5;

		bool anyDropActive = false;
		for (int w = 0; w < activeWaves; w++)
		{
			const float age = t - waveStarts[w];

			if (age <= fallDurationT)
			{
				const float fallT = age * invFallDur;
				const int waterLevel = (int)((float)w * invNumWaves * maxHeight) + 1;
				const int dropY = maxHeight - (int)(fallT * (maxHeight - waterLevel));

				lightManager.SetPosition(lightIdx, float3(
					(float)cx / WORLDSIZE,
					(float)dropY / WORLDSIZE,
					(float)cz / WORLDSIZE
				));

				// Small bright light while falling
				lightManager.SetIntensity(lightIdx, 1.0f);
				anyDropActive = true;

				for (int dz = -dropRadius; dz <= dropRadius; dz++)
				{
					const int dz2i = dz * dz;
					for (int dx = -dropRadius; dx <= dropRadius; dx++)
					{
						if (dx * dx + dz2i > dropRadius2) continue;

						for (int dy = 0; dy < dropHeight; dy++)
						{
							const int y = dropY + dy;
							if (y >= 1 && y < maxHeight + 1)
								scene.Set(cx + dx, y, cz + dz, 1);
						}

						for (int y = dropY + dropHeight; y < maxHeight + 1; y++)
							scene.Set(cx + dx, y, cz + dz, 0);
					}
				}
			}

			// Drop landed — light follows the ripple expanding
			else if (age <= waveSlice)
			{
				const float rippleAge = age - fallDurationT;
				const float rippleT = rippleAge / (waveSlice - fallDurationT);

				// Light stays at center, at the water level
				const int waterLevel = (int)((float)(w + 1) * invNumWaves * maxHeight) + 1;
				lightManager.SetPosition(lightIdx, float3(
					(float)cx / WORLDSIZE,
					(float)waterLevel / WORLDSIZE,
					(float)cz / WORLDSIZE
				));

				// Intensity grows with ripple then fades out
				const float grow = sinf(rippleT * PI);
				lightManager.SetIntensity(lightIdx, grow * 5.0f);
				anyDropActive = true;
			}
		}

		lightManager.SetEnabled(lightIdx, anyDropActive);
	}

	//Digs hole, places roots and cracks floor
	inline void BuildSceneCircleHole(Scene& scene, float currentTime, float start, float end,
		float holeCX = 0.5f, float holeCZ = 0.5f, float holeRadius = 12.0f,
		int rootCount = 8, int crackCount = 8, 
		uint8_t rootMat = 1, uint8_t sceneMat = 1)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const int S = WORLDSIZE;
		const int maxHeight = S - 2;

		const int hcx = (int)(holeCX * S);
		const int hcz = (int)(holeCZ * S);
		const float R = holeRadius;
		const float R2 = R * R;

		const float clearRadius = R * 0.35f; // 35% of hole is always empty
		const float clearR2 = clearRadius * clearRadius;

		const float digProgress = clamp(t / 0.85f, 0.0f, 1.0f);
		const int digDepth = (int)(digProgress * maxHeight);
		const int digY = maxHeight - digDepth;

		uint rngState = 77777;
		auto rng = [](uint& s) -> float {
			s = s * 2654435761u + 1;
			return (float)(s >> 8) / 16777216.0f;
			};

		// --- Cracks ---
		struct Crack
		{
			float dirX, dirZ;
			float length, width, wobble;
		};
		Crack cracks[16];
		const int numCracks = min(crackCount, 16);
		for (int i = 0; i < numCracks; i++)
		{
			const float angle = ((float)i / (float)numCracks) * 2.0f * PI + rng(rngState) * 0.5f;
			cracks[i].dirX = cosf(angle);
			cracks[i].dirZ = sinf(angle);
			cracks[i].length = 10.0f + rng(rngState) * 30.0f;
			cracks[i].width = 1.0f + rng(rngState) * 1.5f;
			cracks[i].wobble = rng(rngState) * 4.0f;
		}

		// --- Roots: start from cylinder wall, curve downward inside the hole ---
		struct Root
		{
			float startAngle;
			float startY;       // normalized, where root enters the cylinder
			float dirX, dirZ;   // initial horizontal direction (toward center)
			float length;
			float radius;
			float droop;        // how much it curves downward
			float curl;         // horizontal curve
		};
		Root roots[16];
		const int numRoots = min(rootCount, 16);
		for (int i = 0; i < numRoots; i++)
		{
			const float angle = rng(rngState) * 2.0f * PI;
			roots[i].startAngle = angle;
			roots[i].startY = 0.05f + rng(rngState) * 0.7f;
			roots[i].dirX = -cosf(angle); // point inward
			roots[i].dirZ = -sinf(angle);
			roots[i].length = fminf(
				R * 0.3f + rng(rngState) * R * 0.4f,
				R - clearRadius - 2.0f
			);
			roots[i].radius = 1.0f + rng(rngState) * 2.0f;
			roots[i].droop = 2.0f + rng(rngState) * 6.0f;
			roots[i].curl = (rng(rngState) - 0.5f) * 3.0f;
		}

		const float crackGrowth = clamp(t / 0.5f, 0.0f, 1.0f);

		//Convert to scene mat
		static bool converted = false;
		if (!converted)
		{
			for (int z = 1; z < S - 1; z++)
				for (int y = 1; y < S - 1; y++)
					for (int x = 1; x < S - 1; x++)
						if (scene.Get(x, y, z) != 0)
							scene.Set(x, y, z, sceneMat);
			converted = true;
		}

		// First pass: dig the hole and cracks
		for (int z = 1; z < S - 1; z++)
		{
			for (int x = 1; x < S - 1; x++)
			{
				const float dx = (float)x - (float)hcx;
				const float dz = (float)z - (float)hcz;
				const float dist2 = dx * dx + dz * dz;
				const float dist = sqrtf(dist2);

				for (int y = maxHeight; y >= 1; y--)
				{
					if (scene.Get(x, y, z) == 0) continue;

					bool remove = false;

					// Main cylinder
					if (dist2 < R2 && y >= digY)
					{
						remove = true;
						// Rough wall
						if (dist > R - 2.0f)
						{
							const float noise = sinf(dx * 0.8f + dz * 1.3f + (float)y * 0.5f) * 1.5f;
							if (dist + noise > R) remove = false;
						}
					}

					// Cone at dig front
					if (!remove && y >= digY - 4 && y < digY)
					{
						const float coneT = (float)(y - (digY - 4)) / 4.0f;
						if (dist2 < (R * coneT) * (R * coneT))
							remove = true;
					}

					// Surface cracks
					if (!remove && y >= maxHeight - 3 && crackGrowth > 0.0f)
					{
						for (int c = 0; c < numCracks; c++)
						{
							const float csx = (float)hcx + cracks[c].dirX * R * 0.8f;
							const float csz = (float)hcz + cracks[c].dirZ * R * 0.8f;
							const float px = (float)x - csx;
							const float pz = (float)z - csz;

							const float along = px * cracks[c].dirX + pz * cracks[c].dirZ;
							if (along < 0.0f || along > cracks[c].length * crackGrowth) continue;

							const float perp = fabsf(px * cracks[c].dirZ - pz * cracks[c].dirX);
							const float wobble = sinf(along * 0.5f) * cracks[c].wobble * 0.3f;
							const float taper = 1.0f - along / (cracks[c].length * crackGrowth);
							const float w = cracks[c].width * taper;

							if (perp + wobble < w)
							{
								const int depth = (int)(3.0f * taper) + 1;
								if (y >= maxHeight - depth)
									remove = true;
							}
						}
					}

					if (remove)
						scene.Set(x, y, z, 0);
				}
			}
		}

		// Second pass: place roots as solid voxels inside the dug hole
		for (int r = 0; r < numRoots; r++)
		{
			// Root only visible after dig passes its depth
			const int rootStartY = maxHeight - (int)(roots[r].startY * maxHeight);
			if (digY > rootStartY) continue;

			// How much of the root is exposed
			const float rootExposure = clamp(
				(float)(rootStartY - digY) / (maxHeight * 0.15f), 0.0f, 1.0f);

			// Root starts at cylinder wall
			const float wallX = (float)hcx + cosf(roots[r].startAngle) * (R - 1.0f);
			const float wallZ = (float)hcz + sinf(roots[r].startAngle) * (R - 1.0f);

			const float segLen = roots[r].length * rootExposure;
			const int segments = (int)(segLen * 2.0f);

			for (int seg = 0; seg <= segments; seg++)
			{
				const float st = (float)seg / fmaxf((float)segments, 1.0f);

				// Root path: curves inward, droops down, curls sideways
				const float rx = wallX + roots[r].dirX * st * segLen
					+ roots[r].curl * st * st;
				const float rz = wallZ + roots[r].dirZ * st * segLen
					- roots[r].curl * st * st * 0.5f;
				const float ry = (float)rootStartY - roots[r].droop * st * st;

				// Root tapers along its length
				const float rootR = roots[r].radius * (1.0f - st * 0.7f);
				const int ir = (int)ceilf(rootR);

				// Place voxels in a sphere at this point
				for (int dz = -ir; dz <= ir; dz++)
					for (int dy = -ir; dy <= ir; dy++)
						for (int dx = -ir; dx <= ir; dx++)
						{
							if (dx * dx + dy * dy + dz * dz > rootR * rootR) continue;

							const int px = (int)rx + dx;
							const int py = (int)ry + dy;
							const int pz = (int)rz + dz;

							if (px < 1 || px > S - 2) continue;
							if (py < 1 || py > S - 2) continue;
							if (pz < 1 || pz > S - 2) continue;

							// Only place inside the dug area
							const float fdx = (float)px - (float)hcx;
							const float fdz = (float)pz - (float)hcz;
							const float fd2 = fdx * fdx + fdz * fdz;
							if (fd2 < R2 && fd2 > clearR2 && py >= digY)
								scene.Set(px, py, pz, rootMat);
						}
			}

			// Small sub-roots branching off
			for (int sub = 0; sub < 3; sub++)
			{
				const float splitT = 0.3f + rng(rngState) * 0.4f;
				const float splitAngle = roots[r].startAngle + (rng(rngState) - 0.5f) * 2.0f;
				const float splitLen = segLen * 0.4f;
				const float splitR = roots[r].radius * 0.5f;

				const float splitX = wallX + roots[r].dirX * splitT * segLen;
				const float splitZ = wallZ + roots[r].dirZ * splitT * segLen;
				const float splitY = (float)rootStartY - roots[r].droop * splitT * splitT;

				const float sdx = -cosf(splitAngle);
				const float sdz = -sinf(splitAngle);

				const int subSegs = (int)(splitLen);
				for (int ss = 0; ss <= subSegs; ss++)
				{
					const float sst = (float)ss / fmaxf((float)subSegs, 1.0f);

					const float sx = splitX + sdx * sst * splitLen;
					const float sz = splitZ + sdz * sst * splitLen;
					const float sy = splitY - (roots[r].droop * 0.5f) * sst * sst;

					const float sr = splitR * (1.0f - sst * 0.8f);
					const int sir = max(1, (int)ceilf(sr));

					for (int dz = -sir; dz <= sir; dz++)
						for (int dy = -sir; dy <= sir; dy++)
							for (int dx = -sir; dx <= sir; dx++)
							{
								if (dx * dx + dy * dy + dz * dz > sr * sr) continue;

								const int px = (int)sx + dx;
								const int py = (int)sy + dy;
								const int pz = (int)sz + dz;

								if (px < 1 || px > S - 2) continue;
								if (py < 1 || py > S - 2) continue;
								if (pz < 1 || pz > S - 2) continue;

								const float fdx = (float)px - (float)hcx;
								const float fdz = (float)pz - (float)hcz;
								const float fd2 = fdx * fdx + fdz * fdz;
								if (fd2 < R2 && fd2 > clearR2 && py >= digY)
									scene.Set(px, py, pz, 1);
							}
				}
			}
		}
	}

	//Creates knight statue
    inline void BuildSceneStatue(Scene& scene, float currentTime, float start, float end, uint8_t statueMat = 1, uint8_t cubeMat = 1)
    {
        const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
        if (t <= 0.0f) return;

        const int S = WORLDSIZE;

        // --- Box fill helper ---
        auto box = [&](uint8_t* map, int x0, int y0, int z0, int x1, int y1, int z1) {
            x0 = max(1, min(x0, S - 2)); x1 = max(1, min(x1, S - 2));
            y0 = max(1, min(y0, S - 2)); y1 = max(1, min(y1, S - 2));
            z0 = max(1, min(z0, S - 2)); z1 = max(1, min(z1, S - 2));
            for (int y = y0; y <= y1; y++)
                for (int z = z0; z <= z1; z++)
                    for (int x = x0; x <= x1; x++)
                        map[x + y * S + z * S * S] = 1;
            };

        // Hollow box — shell only
        auto hollowBox = [&](uint8_t* map, int x0, int y0, int z0, int x1, int y1, int z1) {
            for (int y = y0; y <= y1; y++)
                for (int z = z0; z <= z1; z++)
                    for (int x = x0; x <= x1; x++)
                    {
                        if (x > x0 && x < x1 && y > y0 && y < y1 && z > z0 && z < z1) continue;
                        if (x < 1 || x > S - 2 || y < 1 || y > S - 2 || z < 1 || z > S - 2) continue;
                        map[x + y * S + z * S * S] = 1;
                    }
            };

        // Clear a box region
        auto carve = [&](uint8_t* map, int x0, int y0, int z0, int x1, int y1, int z1) {
            x0 = max(1, x0); x1 = min(x1, S - 2);
            y0 = max(1, y0); y1 = min(y1, S - 2);
            z0 = max(1, z0); z1 = min(z1, S - 2);
            for (int y = y0; y <= y1; y++)
                for (int z = z0; z <= z1; z++)
                    for (int x = x0; x <= x1; x++)
                        map[x + y * S + z * S * S] = 0;
            };

        // --- Precompute warrior ---
        static uint8_t* statueMap = nullptr;
        static bool computed = false;

        if (!statueMap) statueMap = new uint8_t[S * S * S];

		if (!computed)
		{
			memset(statueMap, 0, S * S * S);

			const int cx = 64;
			const int cz = 64;

			// ============ PEDESTAL — flat, more room for statue ============
			box(statueMap, cx - 34, 1, cz - 28, cx + 34, 4, cz + 28);
			box(statueMap, cx - 30, 5, cz - 24, cx + 30, 7, cz + 24);
			box(statueMap, cx - 26, 8, cz - 20, cx + 26, 10, cz + 20);
			carve(statueMap, cx - 32, 2, cz - 26, cx - 28, 3, cz - 22);
			carve(statueMap, cx + 28, 2, cz + 22, cx + 32, 3, cz + 26);

			// ============ FEET ============
			box(statueMap, cx - 14, 11, cz - 6, cx - 4, 14, cz + 10);
			box(statueMap, cx + 4, 11, cz - 6, cx + 14, 14, cz + 10);

			// ============ LEGS ============
			// Left
			box(statueMap, cx - 13, 15, cz - 4, cx - 5, 48, cz + 4);
			box(statueMap, cx - 14, 17, cz + 3, cx - 4, 40, cz + 6);
			box(statueMap, cx - 15, 38, cz - 5, cx - 3, 46, cz + 7);
			box(statueMap, cx - 16, 40, cz + 4, cx - 2, 44, cz + 8);
			carve(statueMap, cx - 9, 20, cz + 5, cx - 9, 36, cz + 6);
			carve(statueMap, cx - 14, 39, cz - 3, cx - 4, 39, cz + 3);

			// Right
			box(statueMap, cx + 5, 15, cz - 4, cx + 13, 48, cz + 4);
			box(statueMap, cx + 4, 17, cz + 3, cx + 14, 40, cz + 6);
			box(statueMap, cx + 3, 38, cz - 5, cx + 15, 46, cz + 7);
			box(statueMap, cx + 2, 40, cz + 4, cx + 16, 44, cz + 8);
			carve(statueMap, cx + 9, 20, cz + 5, cx + 9, 36, cz + 6);
			carve(statueMap, cx + 4, 39, cz - 3, cx + 14, 39, cz + 3);

			// Between legs
			carve(statueMap, cx - 4, 11, cz - 6, cx + 4, 48, cz + 6);

			// ============ TASSETS ============
			box(statueMap, cx - 16, 46, cz - 6, cx + 16, 54, cz + 6);
			box(statueMap, cx - 18, 46, cz - 7, cx + 18, 49, cz + 7);
			carve(statueMap, cx - 1, 46, cz - 7, cx + 1, 52, cz + 7);
			carve(statueMap, cx - 9, 47, cz - 6, cx - 8, 53, cz + 6);
			carve(statueMap, cx + 8, 47, cz - 6, cx + 9, 53, cz + 6);

			// Belt
			box(statueMap, cx - 16, 52, cz - 7, cx + 16, 55, cz + 7);
			box(statueMap, cx - 3, 52, cz + 7, cx + 3, 55, cz + 9);

			// ============ TORSO — narrow and tall ============
			box(statueMap, cx - 12, 55, cz - 6, cx + 12, 84, cz + 6);
			box(statueMap, cx - 14, 72, cz - 7, cx + 14, 84, cz + 7);
			// Chest plate
			box(statueMap, cx - 12, 64, cz + 6, cx + 12, 82, cz + 8);
			box(statueMap, cx - 1, 56, cz + 7, cx + 1, 80, cz + 9);
			// Pecs
			box(statueMap, cx - 12, 72, cz + 8, cx - 3, 80, cz + 10);
			box(statueMap, cx + 3, 72, cz + 8, cx + 12, 80, cz + 10);
			carve(statueMap, cx - 2, 72, cz + 8, cx + 2, 80, cz + 10);
			// Abs
			for (int row = 0; row < 3; row++)
			{
				int ay = 57 + row * 5;
				box(statueMap, cx - 10, ay, cz + 6, cx - 2, ay + 3, cz + 8);
				box(statueMap, cx + 2, ay, cz + 6, cx + 10, ay + 3, cz + 8);
				carve(statueMap, cx - 1, ay, cz + 6, cx + 1, ay + 3, cz + 8);
			}
			// Back
			box(statueMap, cx - 12, 55, cz - 9, cx + 12, 82, cz - 6);
			carve(statueMap, cx - 1, 55, cz - 9, cx + 1, 82, cz - 7);
			// Waist taper
			carve(statueMap, cx - 14, 55, cz - 4, cx - 12, 68, cz + 4);
			carve(statueMap, cx + 12, 55, cz - 4, cx + 14, 68, cz + 4);

			// ============ NECK ============
			box(statueMap, cx - 4, 84, cz - 4, cx + 4, 90, cz + 4);
			box(statueMap, cx - 6, 84, cz - 5, cx + 6, 87, cz + 5);
			carve(statueMap, cx - 4, 85, cz - 3, cx + 4, 85, cz + 3);

			// ============ SHOULDERS ============
			// Left
			box(statueMap, cx - 26, 80, cz - 8, cx - 10, 90, cz + 8);
			box(statueMap, cx - 28, 82, cz - 7, cx - 10, 88, cz + 7);
			box(statueMap, cx - 27, 84, cz - 9, cx - 11, 86, cz + 9);
			carve(statueMap, cx - 26, 81, cz - 6, cx - 12, 81, cz + 6);
			carve(statueMap, cx - 26, 89, cz - 6, cx - 12, 89, cz + 6);

			// Right
			box(statueMap, cx + 10, 80, cz - 8, cx + 26, 90, cz + 8);
			box(statueMap, cx + 10, 82, cz - 7, cx + 28, 88, cz + 7);
			box(statueMap, cx + 11, 84, cz - 9, cx + 27, 86, cz + 9);
			carve(statueMap, cx + 12, 81, cz - 6, cx + 26, 81, cz + 6);
			carve(statueMap, cx + 12, 89, cz - 6, cx + 26, 89, cz + 6);

			// ============ LEFT ARM — down, holds shield ============
			// Upper arm — clear gap from body
			box(statueMap, cx - 24, 64, cz - 5, cx - 16, 80, cz + 5);
			// Elbow
			box(statueMap, cx - 26, 62, cz - 6, cx - 14, 66, cz + 6);
			carve(statueMap, cx - 24, 63, cz - 4, cx - 16, 65, cz + 4);
			// Forearm
			box(statueMap, cx - 24, 46, cz - 5, cx - 16, 64, cz + 5);
			// Hand
			box(statueMap, cx - 23, 42, cz - 4, cx - 17, 48, cz + 4);

			// ============ SHIELD — closer, thinner, no holes ============
			const int sy = 56;
			const int shz = cz;
			const int shx = cx - 28; // close to arm

			// Top wide section — thin (4 voxels in X)
			box(statueMap, shx - 4, sy - 6, shz - 10, shx, sy + 22, shz + 10);
			box(statueMap, shx - 4, sy + 0, shz - 12, shx, sy + 18, shz + 12);
			box(statueMap, shx - 4, sy + 4, shz - 14, shx, sy + 14, shz + 14);
			// Taper down
			box(statueMap, shx - 4, sy - 14, shz - 10, shx, sy - 4, shz + 10);
			box(statueMap, shx - 4, sy - 20, shz - 8, shx, sy - 12, shz + 8);
			box(statueMap, shx - 4, sy - 26, shz - 6, shx, sy - 18, shz + 6);
			box(statueMap, shx - 4, sy - 30, shz - 4, shx, sy - 24, shz + 4);
			box(statueMap, shx - 4, sy - 34, shz - 2, shx, sy - 28, shz + 2);
			// Dome — slight curve outward
			box(statueMap, shx - 6, sy - 2, shz - 8, shx - 4, sy + 16, shz + 8);
			box(statueMap, shx - 7, sy + 2, shz - 4, shx - 5, sy + 12, shz + 4);
			// Boss
			box(statueMap, shx - 8, sy + 4, shz - 3, shx - 6, sy + 10, shz + 3);
			box(statueMap, shx - 9, sy + 6, shz - 2, shx - 7, sy + 8, shz + 2);
			// Rim — single voxel raised edge
			box(statueMap, shx - 1, sy - 6, shz - 11, shx, sy + 22, shz - 10);
			box(statueMap, shx - 1, sy - 6, shz + 10, shx, sy + 22, shz + 11);
			box(statueMap, shx - 1, sy + 22, shz - 10, shx, sy + 23, shz + 10);
			box(statueMap, shx - 1, sy - 34, shz - 2, shx, sy - 33, shz + 2);
			// Cross
			box(statueMap, shx - 5, sy - 28, shz - 1, shx - 3, sy + 20, shz + 1);
			box(statueMap, shx - 5, sy + 6, shz - 10, shx - 3, sy + 8, shz + 10);
			// Battle marks
			carve(statueMap, shx - 5, sy + 14, shz - 6, shx - 3, sy + 16, shz - 4);
			carve(statueMap, shx - 5, sy - 8, shz + 5, shx - 3, sy - 6, shz + 7);
			// Arm straps
			box(statueMap, shx, sy + 4, shz - 2, cx - 24, sy + 6, shz + 2);
			box(statueMap, shx, sy + 12, shz - 2, cx - 24, sy + 14, shz + 2);

			// ============ RIGHT ARM — bent forward holding sword ============
			// Upper arm — hangs down from shoulder
			box(statueMap, cx + 16, 64, cz - 5, cx + 24, 80, cz + 5);
			// Elbow joint
			box(statueMap, cx + 16, 62, cz - 6, cx + 24, 66, cz + 6);
			carve(statueMap, cx + 18, 63, cz - 4, cx + 22, 65, cz + 4);
			// Forearm — goes FORWARD from elbow (+Z direction)
			box(statueMap, cx + 16, 62, cz + 4, cx + 24, 70, cz + 24);
			// Forearm armor
			box(statueMap, cx + 15, 63, cz + 6, cx + 25, 63, cz + 22);
			box(statueMap, cx + 15, 69, cz + 6, cx + 25, 69, cz + 22);
			// Hand — at end of forearm, grips sword upward
			box(statueMap, cx + 17, 62, cz + 22, cx + 23, 72, cz + 28);

			// ============ SWORD — thin X, wide Z ============
			// Pommel
			box(statueMap, cx + 17, 60, cz + 23, cx + 23, 63, cz + 27);
			// Grip
			box(statueMap, cx + 19, 62, cz + 24, cx + 21, 72, cz + 26);
			// Cross guard — extends in Z
			box(statueMap, cx + 18, 71, cz + 16, cx + 22, 74, cz + 34);
			box(statueMap, cx + 19, 72, cz + 15, cx + 21, 73, cz + 35);
			// Guard finials
			box(statueMap, cx + 19, 71, cz + 14, cx + 21, 74, cz + 16);
			box(statueMap, cx + 19, 71, cz + 34, cx + 21, 74, cz + 36);
			// Blade — 2 thin in X, 12 wide in Z
			box(statueMap, cx + 19, 74, cz + 19, cx + 21, 118, cz + 31);
			// Wider near guard
			box(statueMap, cx + 19, 74, cz + 17, cx + 21, 84, cz + 33);
			// Tip taper
			box(statueMap, cx + 19, 116, cz + 21, cx + 21, 120, cz + 29);
			box(statueMap, cx + 19, 120, cz + 23, cx + 21, 122, cz + 27);
			box(statueMap, cx + 20, 122, cz + 24, cx + 20, 124, cz + 26);
			// Fuller grooves — carved into flat X faces
			carve(statueMap, cx + 19, 78, cz + 22, cx + 19, 114, cz + 28);
			carve(statueMap, cx + 21, 78, cz + 22, cx + 21, 114, cz + 28);

			// ============ HEAD / HELM ============
			box(statueMap, cx - 10, 90, cz - 10, cx + 10, 110, cz + 10);
			box(statueMap, cx - 8, 110, cz - 8, cx + 8, 112, cz + 8);
			// Face plate
			box(statueMap, cx - 8, 90, cz + 10, cx + 8, 108, cz + 12);
			// Eye slit
			carve(statueMap, cx - 7, 102, cz + 10, cx + 7, 104, cz + 13);
			// Nose bar
			box(statueMap, cx - 1, 94, cz + 12, cx + 1, 108, cz + 13);
			// Breathing holes
			for (int row = 0; row < 3; row++)
			{
				int hy = 95 + row * 2;
				carve(statueMap, cx - 5, hy, cz + 10, cx - 4, hy, cz + 13);
				carve(statueMap, cx + 4, hy, cz + 10, cx + 5, hy, cz + 13);
			}
			// Chin guard
			box(statueMap, cx - 8, 90, cz + 11, cx + 8, 95, cz + 14);
			carve(statueMap, cx - 6, 91, cz + 12, cx + 6, 93, cz + 15);
			// Side plates
			box(statueMap, cx - 11, 98, cz - 8, cx - 10, 106, cz + 8);
			box(statueMap, cx + 10, 98, cz - 8, cx + 11, 106, cz + 8);
			// Back
			box(statueMap, cx - 8, 90, cz - 12, cx + 8, 108, cz - 10);
			// Top ridge
			box(statueMap, cx - 1, 110, cz - 6, cx + 1, 114, cz + 6);
			// Rivets
			box(statueMap, cx - 10, 104, cz - 10, cx - 9, 105, cz - 9);
			box(statueMap, cx + 9, 104, cz - 10, cx + 10, 105, cz - 9);
			box(statueMap, cx - 10, 98, cz - 10, cx - 9, 99, cz - 9);
			box(statueMap, cx + 9, 98, cz - 10, cx + 10, 99, cz - 9);
			// Visor hinges
			box(statueMap, cx - 10, 104, cz + 8, cx - 8, 106, cz + 10);
			box(statueMap, cx + 8, 104, cz + 8, cx + 10, 106, cz + 10);

			// ============ HELMET GRILLE — detailed ============
			// Grille area
			box(statueMap, cx - 8, 90, cz + 11, cx + 8, 101, cz + 15);
			// Horizontal slits — 5 rows
			for (int bar = 0; bar < 5; bar++)
			{
				int by = 91 + bar * 2;
				carve(statueMap, cx - 6, by, cz + 12, cx - 2, by, cz + 16);
				carve(statueMap, cx + 2, by, cz + 12, cx + 6, by, cz + 16);
			}
			// Center nose bar — thicker
			box(statueMap, cx - 1, 90, cz + 12, cx + 1, 101, cz + 16);
			// Vertical dividers in grille
			box(statueMap, cx - 4, 91, cz + 14, cx - 4, 99, cz + 15);
			box(statueMap, cx + 4, 91, cz + 14, cx + 4, 99, cz + 15);
			// Raised frame
			box(statueMap, cx - 8, 90, cz + 14, cx - 7, 101, cz + 15);
			box(statueMap, cx + 7, 90, cz + 14, cx + 8, 101, cz + 15);
			box(statueMap, cx - 8, 100, cz + 14, cx + 8, 101, cz + 15);
			box(statueMap, cx - 8, 90, cz + 14, cx + 8, 91, cz + 15);
			// Chin plate — angled below grille
			box(statueMap, cx - 7, 90, cz + 12, cx + 7, 91, cz + 15);
			box(statueMap, cx - 6, 89, cz + 11, cx + 6, 91, cz + 13);
			// Chin point
			box(statueMap, cx - 3, 88, cz + 12, cx + 3, 90, cz + 14);

			// ============ CAPE ============
			box(statueMap, cx - 14, 18, cz - 14, cx + 14, 84, cz - 9);
			box(statueMap, cx - 18, 18, cz - 16, cx + 18, 30, cz - 10);
			box(statueMap, cx - 16, 30, cz - 15, cx + 16, 42, cz - 10);
			for (int fold = 0; fold < 5; fold++)
			{
				int fx = cx - 12 + fold * 6;
				carve(statueMap, fx, 20, cz - 15, fx + 1, 81, cz - 11);
			}
			box(statueMap, cx - 14, 80, cz - 12, cx + 14, 86, cz - 9);
			box(statueMap, cx - 2, 82, cz - 13, cx + 2, 86, cz - 10);
			// Tattered
			carve(statueMap, cx - 16, 18, cz - 14, cx - 12, 21, cz - 11);
			carve(statueMap, cx + 12, 18, cz - 14, cx + 16, 20, cz - 11);
			carve(statueMap, cx - 3, 18, cz - 14, cx + 1, 19, cz - 11);

			computed = true;
		}

		//Flip statue
		static bool flipped = false;
		if (!flipped)
		{
			uint8_t* temp = new uint8_t[S * S * S];
			memcpy(temp, statueMap, S * S * S);
			for (int z = 0; z < S; z++)
				for (int y = 0; y < S; y++)
					for (int x = 0; x < S; x++)
						statueMap[x + y * S + z * S * S] = temp[x + y * S + (S - 1 - z) * S * S];
			delete[] temp;
			flipped = true;
		}

        // --- Chisels ---
        static constexpr int MAX_CHISELS = 6;
        const float carveFinish = 0.85f;

        struct Chisel { float3 pos; float startT; float maxRadius; };
        Chisel chisels[MAX_CHISELS];

        uint rngState = 54321;
        auto rng = [](uint& s) -> float {
            s = s * 2654435761u + 1;
            return (float)(s >> 8) / 16777216.0f;
            };

        const float margin = 2.0f;
        const float fS = (float)S;
        for (int i = 0; i < MAX_CHISELS; i++)
        {
            chisels[i].startT = (float)i / (float)MAX_CHISELS * 0.5f;
            chisels[i].maxRadius = fS * 0.7f + rng(rngState) * fS * 0.3f;

            const float rx = margin + rng(rngState) * (fS - margin * 2.0f);
            const float ry = margin + rng(rngState) * (fS - margin * 2.0f);
            const float rz = margin + rng(rngState) * (fS - margin * 2.0f);

            switch (i)
            {
            case 0: chisels[i].pos = float3(margin, ry, rz);      break;
            case 1: chisels[i].pos = float3(fS - margin, ry, rz); break;
            case 2: chisels[i].pos = float3(rx, fS - margin, rz); break;
            case 3: chisels[i].pos = float3(rx, margin, rz);      break;
            case 4: chisels[i].pos = float3(rx, ry, margin);      break;
            case 5: chisels[i].pos = float3(rx, ry, fS - margin); break;
            }
        }

        float chiselR2[MAX_CHISELS];
        for (int c = 0; c < MAX_CHISELS; c++)
        {
            if (t < chisels[c].startT) { chiselR2[c] = -1.0f; continue; }
            const float age = clamp(
                (t - chisels[c].startT) / (carveFinish - chisels[c].startT),
                0.0f, 1.0f);
            const float r = age * age * chisels[c].maxRadius;
            chiselR2[c] = r * r;
        }

        const float cleanBlend = clamp((t - carveFinish) / (1.0f - carveFinish), 0.0f, 1.0f);

        for (int z = 1; z < S - 1; z++)
        {
            const float fz = (float)z;
            for (int x = 1; x < S - 1; x++)
            {
                const float fx = (float)x;
                for (int y = 1; y < S - 1; y++)
                {
                    const int idx = x + y * S + z * S * S;

                    if (statueMap[idx])
                    {
                        scene.Set(x, y, z, statueMat);
                        continue;
                    }

                    const float fy = (float)y;
                    bool carved = false;

                    for (int c = 0; c < MAX_CHISELS; c++)
                    {
                        if (chiselR2[c] < 0.0f) continue;
                        const float dx = fx - chisels[c].pos.x;
                        const float dy = fy - chisels[c].pos.y;
                        const float dz = fz - chisels[c].pos.z;
                        if (dx * dx + dy * dy + dz * dz < chiselR2[c])
                        {
                            carved = true;
                            break;
                        }
                    }

                    if (!carved && cleanBlend > 0.0f)
                        carved = true;

                    scene.Set(x, y, z, carved ? 0 : cubeMat);
                }
            }
        }
    }

	inline void SceneLightningStrikes(
		Scene& scene, float currentTime, float start, float end,
		int totalBolts = 12, float boltDuration = 0.4f, float boltGap = 0.15f,
		uint8_t boltMat = 1, int boltThickness = 2, int branchCount = 3,
		uint seed = 98765)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const float elapsed = currentTime - start;
		const float duration = end - start;
		const int S = WORLDSIZE;
		const float cx = S * 0.5f;
		const float cy = S * 0.5f;
		const float cz = S * 0.5f;

		auto hash = [](uint s) -> uint {
			s ^= s >> 16;
			s *= 0x45d9f3bu;
			s ^= s >> 16;
			s *= 0x45d9f3bu;
			s ^= s >> 16;
			return s;
			};
		auto randF = [&](uint id, uint ch) -> float {
			return (float)(hash(seed + id * 17u + ch * 7919u) & 0xFFFFu) / 65535.0f;
			};

		// Place a thick voxel dot
		auto placeThick = [&](int px, int py, int pz, int radius) {
			for (int dz = -radius; dz <= radius; dz++)
				for (int dy = -radius; dy <= radius; dy++)
					for (int dx = -radius; dx <= radius; dx++)
					{
						if (dx * dx + dy * dy + dz * dz > radius * radius) continue;
						const int nx = px + dx, ny = py + dy, nz = pz + dz;
						if (nx < 1 || nx > S - 2) continue;
						if (ny < 1 || ny > S - 2) continue;
						if (nz < 1 || nz > S - 2) continue;
						scene.Set(nx, ny, nz, boltMat);
					}
			};

		// Clear a thick voxel dot
		auto clearThick = [&](int px, int py, int pz, int radius) {
			for (int dz = -radius; dz <= radius; dz++)
				for (int dy = -radius; dy <= radius; dy++)
					for (int dx = -radius; dx <= radius; dx++)
					{
						if (dx * dx + dy * dy + dz * dz > radius * radius) continue;
						const int nx = px + dx, ny = py + dy, nz = pz + dz;
						if (nx < 1 || nx > S - 2) continue;
						if (ny < 1 || ny > S - 2) continue;
						if (nz < 1 || nz > S - 2) continue;
						scene.Set(nx, ny, nz, 0);
					}
			};

		// Walk a jagged bolt from start to target, storing positions
		// Returns number of segments placed
		static constexpr int MAX_BOLT_SEGMENTS = 256;

		struct BoltPath
		{
			int x[MAX_BOLT_SEGMENTS], y[MAX_BOLT_SEGMENTS], z[MAX_BOLT_SEGMENTS];
			int count;
		};

		auto generateBolt = [&](float3 from, float3 to, uint boltSeed, BoltPath& path) {
			path.count = 0;

			float3 pos = from;
			const float3 dir = to - from;
			const float totalDist = length(dir);
			const float3 fwd = dir / totalDist;

			const float stepSize = 3.0f;
			const float jitter = 8.0f;
			const int steps = (int)(totalDist / stepSize);

			uint rng = boltSeed;
			auto rngF = [&]() -> float {
				rng = rng * 2654435761u + 1;
				return (float)(rng >> 8) / 16777216.0f;
				};

			for (int step = 0; step <= steps && path.count < MAX_BOLT_SEGMENTS; step++)
			{
				const float progress = (float)step / (float)steps;

				// Jitter perpendicular to direction — stronger in the middle, weak at endpoints
				const float jitterStrength = jitter * sinf(progress * PI);

				// Build a perpendicular frame
				float3 worldUp = fabsf(fwd.y) < 0.99f ? float3(0, 1, 0) : float3(1, 0, 0);
				float3 right = normalize(cross(worldUp, fwd));
				float3 up = normalize(cross(fwd, right));

				float3 offset = right * (rngF() - 0.5f) * jitterStrength
					+ up * (rngF() - 0.5f) * jitterStrength;

				float3 p = from + fwd * (progress * totalDist) + offset;

				path.x[path.count] = clamp((int)p.x, 1, S - 2);
				path.y[path.count] = clamp((int)p.y, 1, S - 2);
				path.z[path.count] = clamp((int)p.z, 1, S - 2);
				path.count++;
			}
			};

		// Draw a bolt path with thickness
		auto drawBolt = [&](const BoltPath& path, int thickness, float intensity) {
			const int rad = max(1, (int)(thickness * intensity));
			for (int i = 0; i < path.count; i++)
				placeThick(path.x[i], path.y[i], path.z[i], rad);
			};

		// Clear a bolt path
		auto clearBolt = [&](const BoltPath& path, int thickness) {
			for (int i = 0; i < path.count; i++)
				clearThick(path.x[i], path.y[i], path.z[i], thickness);
			};

		// Process each bolt
		for (int b = 0; b < totalBolts; b++)
		{
			// Each bolt fires at a staggered time
			const float boltStart = (float)b / (float)totalBolts * (duration - boltDuration);
			const float boltElapsed = elapsed - boltStart;

			// Bolt not active yet or already done
			if (boltElapsed < -0.01f || boltElapsed > boltDuration + boltGap) continue;

			// --- Origin: random point on scene edges ---
			const int face = (int)(randF(b, 0) * 6.0f) % 6;
			float ox, oy, oz;
			const float margin = 4.0f;
			const float inner = (float)(S - 2) - margin;

			switch (face)
			{
			case 0: ox = margin;      oy = margin + randF(b, 1) * inner; oz = margin + randF(b, 2) * inner; break;
			case 1: ox = S - margin;  oy = margin + randF(b, 1) * inner; oz = margin + randF(b, 2) * inner; break;
			case 2: oy = margin;      ox = margin + randF(b, 1) * inner; oz = margin + randF(b, 2) * inner; break;
			case 3: oy = S - margin;  ox = margin + randF(b, 1) * inner; oz = margin + randF(b, 2) * inner; break;
			case 4: oz = margin;      ox = margin + randF(b, 1) * inner; oy = margin + randF(b, 2) * inner; break;
			default:oz = S - margin;  ox = margin + randF(b, 1) * inner; oy = margin + randF(b, 2) * inner; break;
			}

			const float3 origin = float3(ox, oy, oz);
			const float3 target = float3(cx + (randF(b, 10) - 0.5f) * 8.0f,
				cy + (randF(b, 11) - 0.5f) * 8.0f,
				cz + (randF(b, 12) - 0.5f) * 8.0f);

			// --- Flash timing ---
			// Bolt flashes bright, then flickers, then fades
			const float boltT = clamp(boltElapsed / boltDuration, 0.0f, 1.0f);

			// In the gap after duration — clear only
			if (boltElapsed > boltDuration)
			{
				BoltPath mainPath;
				generateBolt(origin, target, hash(seed + b * 31u), mainPath);
				clearBolt(mainPath, boltThickness + 1);

				// Clear branches too
				for (int br = 0; br < branchCount; br++)
				{
					const int splitIdx = (int)(randF(b, 20 + br) * (float)mainPath.count * 0.7f);
					if (splitIdx >= mainPath.count) continue;
					const float3 branchStart = float3(
						(float)mainPath.x[splitIdx],
						(float)mainPath.y[splitIdx],
						(float)mainPath.z[splitIdx]);
					const float3 branchEnd = branchStart + (target - origin) * 0.3f
						+ float3(
							(randF(b, 30 + br) - 0.5f) * 30.0f,
							(randF(b, 40 + br) - 0.5f) * 30.0f,
							(randF(b, 50 + br) - 0.5f) * 30.0f);
					BoltPath branchPath;
					generateBolt(branchStart, branchEnd, hash(seed + b * 31u + br * 53u + 999u), branchPath);
					clearBolt(branchPath, boltThickness);
				}
				continue;
			}

			// Flash envelope: bright spike then flicker
			float intensity;
			if (boltT < 0.05f)
				intensity = boltT / 0.05f; // instant strike
			else if (boltT < 0.15f)
				intensity = 1.0f; // full brightness
			else if (boltT < 0.4f)
			{
				// Flicker — rapid on/off
				const float flickerT = (boltT - 0.15f) / 0.25f;
				const float flicker = sinf(flickerT * 30.0f * PI);
				intensity = flicker > 0.0f ? 1.0f : 0.3f;
			}
			else
			{
				// Fade out
				intensity = 1.0f - (boltT - 0.4f) / 0.6f;
			}

			if (intensity <= 0.05f)
			{
				// Too dim, clear
				BoltPath mainPath;
				generateBolt(origin, target, hash(seed + b * 31u), mainPath);
				clearBolt(mainPath, boltThickness + 1);
				continue;
			}

			// --- Generate and draw main bolt ---
			BoltPath mainPath;
			generateBolt(origin, target, hash(seed + b * 31u), mainPath);
			drawBolt(mainPath, boltThickness, intensity);

			// --- Branches ---
			for (int br = 0; br < branchCount; br++)
			{
				// Branch splits off partway along the main bolt
				const int splitIdx = (int)(randF(b, 20 + br) * (float)mainPath.count * 0.7f);
				if (splitIdx >= mainPath.count) continue;

				const float3 branchStart = float3(
					(float)mainPath.x[splitIdx],
					(float)mainPath.y[splitIdx],
					(float)mainPath.z[splitIdx]);

				// Branch goes roughly toward center but veers off
				const float3 branchEnd = branchStart + (target - origin) * 0.3f
					+ float3(
						(randF(b, 30 + br) - 0.5f) * 30.0f,
						(randF(b, 40 + br) - 0.5f) * 30.0f,
						(randF(b, 50 + br) - 0.5f) * 30.0f);

				BoltPath branchPath;
				generateBolt(branchStart, branchEnd, hash(seed + b * 31u + br * 53u + 999u), branchPath);
				drawBolt(branchPath, max(1, boltThickness - 1), intensity * 0.7f);
			}
		}
	}

	inline void PulseSceneVoxels(Scene& scene, float currentTime, float start, float end, int pulseCount = 3)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const int S = WORLDSIZE;
		const float cx = S * 0.5f;
		const float cy = S * 0.5f;
		const float cz = S * 0.5f;

		// Snapshot original voxels once
		static uint8_t* snapshot = nullptr;
		static bool captured = false;

		if (!snapshot) snapshot = new uint8_t[S * S * S];

		if (!captured)
		{
			for (int z = 0; z < S; z++)
				for (int y = 0; y < S; y++)
					for (int x = 0; x < S; x++)
						snapshot[x + y * S + z * S * S] = scene.Get(x, y, z);
			captured = true;
		}

		// Pulse wave: sinusoidal, goes out and back per cycle
		const float wave = sinf(t * (float)pulseCount * 2.0f * PI);
		const float strength = wave * 12.0f; // max 4 voxels displacement

		// Clear scene
		for (int z = 1; z < S - 1; z++)
			for (int y = 1; y < S - 1; y++)
				for (int x = 1; x < S - 1; x++)
					scene.Set(x, y, z, 0);

		// Place voxels at displaced positions
		for (int z = 1; z < S - 1; z++)
		{
			for (int y = 1; y < S - 1; y++)
			{
				for (int x = 1; x < S - 1; x++)
				{
					const uint8_t v = snapshot[x + y * S + z * S * S];
					if (!v) continue;

					// Direction from center
					const float dx = (float)x - cx;
					const float dy = (float)y - cy;
					const float dz = (float)z - cz;
					const float dist = sqrtf(dx * dx + dy * dy + dz * dz);

					if (dist < 0.001f)
					{
						scene.Set(x, y, z, v);
						continue;
					}

					const float invDist = 1.0f / dist;
					const int nx = clamp((int)((float)x + dx * invDist * strength), 1, S - 2);
					const int ny = clamp((int)((float)y + dy * invDist * strength), 1, S - 2);
					const int nz = clamp((int)((float)z + dz * invDist * strength), 1, S - 2);

					const uint8_t existing = scene.Get(nx, ny, nz);
					if (v >= existing)
						scene.Set(nx, ny, nz, v);
				}
			}
		}
	}

	//Grows pulsing sphere to cube
	inline void PulseSceneGrow(Scene& scene, float currentTime, float start, float end, int pulseCount = 3, uint8_t growMat = 1)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const int S = WORLDSIZE;
		const float cx = S * 0.5f;
		const float cy = S * 0.5f;
		const float cz = S * 0.5f;
		const float maxRadius = sqrtf(cx * cx + cy * cy + cz * cz);

		static uint8_t* original = nullptr;
		static bool captured = false;

		if (!original) original = new uint8_t[S * S * S];

		if (!captured)
		{
			for (int z = 0; z < S; z++)
				for (int y = 0; y < S; y++)
					for (int x = 0; x < S; x++)
						original[x + y * S + z * S * S] = scene.Get(x, y, z);
			captured = true;
		}

		const float baseRadius = t * maxRadius;
		const float wave = sinf(t * (float)pulseCount * 2.0f * PI);
		const float pulseStrength = (1.0f - t) * 6.0f;
		const float pulse = wave * pulseStrength;
		const float currentRadius = baseRadius + pulse;

		for (int z = 1; z < S - 1; z++)
		{
			const float dz = (float)z - cz;
			const float dz2 = dz * dz;

			for (int x = 1; x < S - 1; x++)
			{
				const float dx = (float)x - cx;
				const float dx2 = dx * dx;

				for (int y = 1; y < S - 1; y++)
				{
					const int idx = x + y * S + z * S * S;

					// Original voxels keep their material
					if (original[idx])
					{
						scene.Set(x, y, z, original[idx]);
						continue;
					}

					const float dy = (float)y - cy;
					const float dist = sqrtf(dx2 + dy * dy + dz2);

					if (dist < currentRadius)
						scene.Set(x, y, z, growMat);
					else
						scene.Set(x, y, z, 0);
				}
			}
		}
	}

	inline void ChangeSceneMaterials(Scene& scene, float currentTime, float start, float end, int matIdx, float edgeSoftness = 12.0f)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const int S = WORLDSIZE;
		const float cx = S * 0.5f;
		const float cz = S * 0.5f;

		static uint8_t* original = nullptr;
		static bool captured = false;

		if (!original) original = new uint8_t[S * S * S];

		if (!captured)
		{
			for (int z = 0; z < S; z++)
				for (int y = 0; y < S; y++)
					for (int x = 0; x < S; x++)
						original[x + y * S + z * S * S] = scene.Get(x, y, z);
			captured = true;
		}

		// Force complete — no stragglers
		if (t >= 0.99f)
		{
			for (int z = 1; z < S - 1; z++)
				for (int y = 1; y < S - 1; y++)
					for (int x = 1; x < S - 1; x++)
					{
						const int idx = x + y * S + z * S * S;
						if (original[idx] == 0) continue;
						scene.Set(x, y, z, (uint8_t)matIdx);
					}
			return;
		}

		const float maxRadius = sqrtf(cx * cx + cz * cz);
		const float topY = (float)(S - 2);

		const float spreadTime = 0.3f;
		const float spreadRadius = clamp(t / spreadTime, 0.0f, 1.0f) * (maxRadius + edgeSoftness);
		const float downT = clamp((t - spreadTime) / (0.65f), 0.0f, 1.0f); // finish at 95%
		const float downY = topY - downT * (topY + edgeSoftness);

		for (int y = S - 2; y >= 1; y--)
		{
			const float fy = (float)y;

			for (int z = 1; z < S - 1; z++)
			{
				const float dz = (float)z - cz;

				for (int x = 1; x < S - 1; x++)
				{
					const int idx = x + y * S + z * S * S;
					if (original[idx] == 0) continue;

					const float dx = (float)x - cx;
					const float xzDist = sqrtf(dx * dx + dz * dz);

					float ahead;

					if (fy >= topY - 1.0f)
					{
						ahead = spreadRadius - xzDist;
					}
					else
					{
						if (t < spreadTime)
						{
							scene.Set(x, y, z, original[idx]);
							continue;
						}
						ahead = fy - downY;
					}

					if (ahead < -edgeSoftness)
					{
						scene.Set(x, y, z, original[idx]);
						continue;
					}

					if (ahead > edgeSoftness)
					{
						scene.Set(x, y, z, (uint8_t)matIdx);
						continue;
					}

					const float blend = (ahead + edgeSoftness) / (edgeSoftness * 2.0f);

					const float n1 = sinf((float)x * 1.7f + (float)z * 2.3f) * 0.25f;
					const float n2 = sinf((float)x * 0.6f + (float)z * 0.9f + fy * 0.4f) * 0.15f;
					const float n3 = sinf((float)x * 3.1f + (float)z * 1.4f) * 0.1f;
					const float crack = (sinf((float)x * 5.0f + (float)z * 7.0f + fy * 3.0f) > 0.3f) ? 0.15f : -0.15f;

					if (blend + n1 + n2 + n3 + crack > 0.5f)
						scene.Set(x, y, z, (uint8_t)matIdx);
					else
						scene.Set(x, y, z, original[idx]);
				}
			}
		}
	}

	inline void BreakSceneFloor(Scene& scene, float currentTime, float start, float end,
		int holeCount = 8, uint seed = 55555, int height = 5)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const int S = WORLDSIZE;

		uint rngState = seed;
		auto rng = [](uint& s) -> float {
			s = s * 2654435761u + 1;
			return (float)(s >> 8) / 16777216.0f;
			};

		static constexpr int MAX_HOLES = 24;
		const int numHoles = min(holeCount, MAX_HOLES);

		struct BreakPoint
		{
			float x, z;
			float startT;
			float maxRadius;
			float crackAngle; // main crack direction
		};

		BreakPoint holes[MAX_HOLES];
		for (int i = 0; i < numHoles; i++)
		{
			holes[i].x = 4.0f + rng(rngState) * (S - 8.0f);
			holes[i].z = 4.0f + rng(rngState) * (S - 8.0f);
			holes[i].startT = (float)i / (float)numHoles * 0.5f;
			holes[i].maxRadius = (float)S * 0.3f + rng(rngState) * (float)S * 0.4f; // 38-90 voxels
			holes[i].crackAngle = rng(rngState) * 2.0f * PI;
		}

		// Precompute radii
		float holeR2[MAX_HOLES];
		for (int h = 0; h < numHoles; h++)
		{
			if (t < holes[h].startT) { holeR2[h] = -1.0f; continue; }
			const float age = clamp(
				(t - holes[h].startT) / (0.85f - holes[h].startT),
				0.0f, 1.0f);
			const float r = age * age * holes[h].maxRadius;
			holeR2[h] = r * r;
		}

		// Force clear at the end
		const float cleanT = clamp((t - 0.85f) / 0.15f, 0.0f, 1.0f);

		for (int z = 1; z < S - 1; z++)
		{
			const float fz = (float)z;

			for (int x = 1; x < S - 1; x++)
			{
				// Only affect the floor (y=0)
				if (scene.Get(x, 0, z) == 0) continue;

				const float fx = (float)x;
				bool removed = false;

				// Check break points
				for (int h = 0; h < numHoles; h++)
				{
					if (holeR2[h] < 0.0f) continue;

					const float dx = fx - holes[h].x;
					const float dz = fz - holes[h].z;
					const float d2 = dx * dx + dz * dz;

					if (d2 < holeR2[h])
					{
						removed = true;
						break;
					}
				}

				// Cracks radiating from each hole
				if (!removed)
				{
					for (int h = 0; h < numHoles; h++)
					{
						if (holeR2[h] < 0.0f) continue;

						const float r = sqrtf(holeR2[h]);
						const float dx = fx - holes[h].x;
						const float dz = fz - holes[h].z;
						const float dist = sqrtf(dx * dx + dz * dz);

						if (dist > r + r * 1.5f) continue; // cracks extend 1.5x beyond hole

						// 4 crack lines per hole
						for (int c = 0; c < 4; c++)
						{
							const float angle = holes[h].crackAngle + (float)c * PI * 0.5f;
							const float cdx = cosf(angle);
							const float cdz = sinf(angle);

							// Distance along crack
							const float along = dx * cdx + dz * cdz;
							if (along < 0.0f || along > r * 2.5f) continue;

							// Perpendicular distance
							const float perp = fabsf(dx * cdz - dz * cdx);

							// Crack tapers away from hole
							const float taper = 1.0f - clamp(along / (r * 2.5f), 0.0f, 1.0f);
							const float width = 1.5f * taper;

							// Wobble
							const float wobble = sinf(along * 0.7f + (float)c * 2.0f) * 0.5f;

							if (perp + wobble < width)
							{
								removed = true;
								break;
							}
						}
						if (removed) break;
					}
				}

				// Force clear remaining at the end
				if (!removed && cleanT > 0.0f)
					removed = cleanT > 0.5f;

				if (removed)
					for (int y = 0; y < height; y++)
						scene.Set(x, y, z, 0x00);
			}
		}
	}

	//Pulses intensity
	inline void LightPulse(
		LightManager& lightManager, uint lightIdx,
		float currentTime, float start, float end,
		int pulseCount = 4,
		float minIntensity = 0.0f,
		float maxIntensity = 5.0f)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		const float wave = (sinf(t * (float)pulseCount * 2.0f * PI - PI * 0.5f) + 1.0f) * 0.5f;
		const float intensity = minIntensity + wave * (maxIntensity - minIntensity);
		lightManager.SetIntensity(lightIdx, intensity);
	}

	//Pulses spotlight cone angle wider then back to normal
	inline void SpotlightAnglePulse(
		LightManager& lightManager, uint lightIdx,
		float currentTime, float start, float end,
		int pulseCount = 4,
		float minAngle = 15.0f,
		float maxAngle = 90.0f)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		const float wave = (sinf(t * (float)pulseCount * 2.0f * PI - PI * 0.5f) + 1.0f) * 0.5f;
		const float angle = minAngle + wave * (maxAngle - minAngle);
		lightManager.SetAngle(lightIdx, angle);
	}

	//Spotlight aims at points circling around a center target
	inline void SpotlightCircle(
		LightManager& lightManager, uint lightIdx,
		float currentTime, float start, float end,
		int loopCount = 3,
		float3 center = float3(0.5f, 0.5f, 0.5f),
		float radius = 0.2f)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);

		const float3 pos = lightManager.GetPosition(lightIdx);

		// Circle target
		const float angle = t * (float)loopCount * 2.0f * PI;
		const float3 circleTarget = float3(
			center.x + cosf(angle) * radius,
			center.y,
			center.z + sinf(angle) * radius
		);

		// Starting/ending direction — straight down
		const float3 restTarget = float3(pos.x, center.y, pos.z);

		// Ease in during first 10%, ease out during last 10%
		float blend;
		if (t < 0.1f)
			blend = t / 0.1f;
		else if (t > 0.9f)
			blend = (1.0f - t) / 0.1f;
		else
			blend = 1.0f;                         // fully in circle

		// Smooth the transitions
		blend = blend * blend * (3.0f - 2.0f * blend); // smoothstep

		const float3 target = restTarget + blend * (circleTarget - restTarget);
		const float3 dir = -normalize(target - pos);
		lightManager.SetDirection(lightIdx, dir);
	}

	//Clean orbit with wave pattern
	inline SplinePath CreateOrbitSpline(
		float3 center, float radius,
		float minY, float maxY,
		int numLoops, int wavesPerLoop, int pointsPerLoop,
		float3 startPos = float3(0.9f, 0.5f, 0.5f))
	{
		SplinePath spline;
		const int totalPoints = numLoops * pointsPerLoop + 1;

		for (int i = 0; i < totalPoints; i++)
		{
			const float t = (float)i / (float)(totalPoints - 1);
			const float startAngle = atan2f(startPos.z - center.z, startPos.x - center.x);
			const float angle = startAngle + t * numLoops * 2.0f * PI;

			const float x = center.x + cosf(angle) * radius;
			const float z = center.z + sinf(angle) * radius;

			const float waveT = t * numLoops * wavesPerLoop * 2.0f * PI;
			const float yBlend = (sinf(waveT) + 1.0f) * 0.5f;
			const float y = minY + yBlend * (maxY - minY);

			spline.AddPoint(float3(x, y, z));
		}

		return spline;
	}

	//Wanders along a sphere surface with smooth random-ish motion
	inline SplinePath CreateSphereWanderSpline(
		float3 center, float radius,
		int numPoints,
		float3 startPos = float3(0.5f, 0.9f, 0.5f),
		uint seed = 12345)
	{
		SplinePath spline;
		static constexpr int MAX_WANDER_POINTS = 128;
		numPoints = min(numPoints, MAX_WANDER_POINTS);

		// Hash-based RNG that actually works
		auto rng = [](uint& s) -> float {
			s = s * 2654435761u + 1;
			return (float)(s >> 8) / 16777216.0f; // 0 to 1
			};

		// Generate random points on sphere
		float3 points[MAX_WANDER_POINTS];
		points[0] = startPos;

		for (int i = 1; i < numPoints; i++)
		{
			const float theta = rng(seed) * 2.0f * PI;
			const float phi = 0.3f * PI + rng(seed) * 0.4f * PI;

			points[i] = float3(
				center.x + radius * sinf(phi) * cosf(theta),
				center.y + radius * cosf(phi),
				center.z + radius * sinf(phi) * sinf(theta)
			);
		}

		// Nearest-neighbor sort
		float3 sorted[MAX_WANDER_POINTS];
		bool used[MAX_WANDER_POINTS];
		memset(used, 0, sizeof(used));

		sorted[0] = points[0];
		used[0] = true;

		for (int i = 1; i < numPoints; i++)
		{
			float bestDist = 1e30f;
			int bestIdx = 0;
			for (int j = 0; j < numPoints; j++)
			{
				if (used[j]) continue;
				const float3 diff = sorted[i - 1] - points[j];
				const float d = dot(diff, diff);
				if (d < bestDist)
				{
					bestDist = d;
					bestIdx = j;
				}
			}
			sorted[i] = points[bestIdx];
			used[bestIdx] = true;
		}

		// Ease last quarter back toward start on sphere surface
		const int blendCount = max(3, numPoints / 4);
		for (int i = 0; i < blendCount; i++)
		{
			const int idx = numPoints - blendCount + i;
			const float blend = (float)(i + 1) / (float)(blendCount + 1);
			const float3 dirA = normalize(sorted[idx] - center);
			const float3 dirB = normalize(startPos - center);
			sorted[idx] = center + normalize(dirA * (1.0f - blend) + dirB * blend) * radius;
		}

		// Build spline: startPos -> wandering -> startPos
		// Duplicate start at beginning and end so Catmull-Rom has tangent context
		spline.AddPoint(startPos);  // Catmull-Rom needs this for tangent at start
		for (int i = 0; i < numPoints; i++)
			spline.AddPoint(sorted[i]);
		spline.AddPoint(startPos);  // return to start
		spline.AddPoint(startPos);  // Catmull-Rom needs this for tangent at end

		return spline;
	}

	inline void SphereDragonOnSpline(
		PrimitiveManager& primManager, const SplinePath& spline,
		float currentTime, float start, float end,
		uint startIdx = 0, uint totalSpheres = 1000,
		float bodyRadius = 0.03f, float speed = 2.0f,
		float waveAmp = 0.01f, float waveFreq = 0.8f)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		if (t <= 0.0f) return;

		const float maxT = (float)(spline.PointCount() - 1);
		if (maxT < 1.0f) return;

		const float spawnT = clamp(t / 0.3f, 0.0f, 1.0f);
		const uint activeSpheres = (uint)(spawnT * (float)totalSpheres);
		if (activeSpheres == 0) return;

		// Head overshoots so the dragon slides off the spline end
		const float headT = t * (maxT * 1.5f);
		uint idx = startIdx;
		float currentSplineParam = headT;
		bool budgetExhausted = false;

		auto getPos = [&](float st) -> float3 {
			return spline.Evaluate(clamp(st, 0.0f, maxT));
			};
		auto getTan = [&](float st) -> float3 {
			return spline.EvaluateTangent(clamp(st, 0.0f, maxT));
			};
		auto getFrame = [](const float3& tangent, float3& right, float3& up) {
			float3 fwd = normalize(tangent);
			float3 worldUp = fabsf(fwd.y) < 0.99f ? float3(0, 1, 0) : float3(1, 0, 0);
			right = normalize(cross(worldUp, fwd));
			up = normalize(cross(fwd, right));
			};
		auto place = [&](const float3& pos) -> bool {
			if (idx >= startIdx + activeSpheres || idx >= primManager.GetSphereCount())
			{
				budgetExhausted = true;
				return false;
			}
			if (currentSplineParam > maxT || currentSplineParam < 0.0f)
				primManager.GetSphere(idx++).position = float3(-10.0f);
			else
				primManager.GetSphere(idx++).position = pos;
			return true;
			};

		float3 headPos = getPos(headT);
		float3 headTan = getTan(headT);
		float3 headFwd = normalize(headTan);
		float3 headRight, headUp;
		getFrame(headTan, headRight, headUp);

		const float R = bodyRadius;

		// =======================================================================
		// HEAD — ~120 spheres, full Chinese dragon
		// =======================================================================
		currentSplineParam = headT;

		// --- Snout / muzzle ---
		place(headPos + headFwd * R * 2.8f);
		place(headPos + headFwd * R * 2.8f + headRight * R * 0.4f);
		place(headPos + headFwd * R * 2.8f - headRight * R * 0.4f);
		place(headPos + headFwd * R * 2.8f + headUp * R * 0.2f);
		place(headPos + headFwd * R * 2.8f - headUp * R * 0.15f);
		place(headPos + headFwd * R * 2.6f + headRight * R * 0.7f);
		place(headPos + headFwd * R * 2.6f - headRight * R * 0.7f);
		place(headPos + headFwd * R * 2.6f + headRight * R * 0.7f + headUp * R * 0.2f);
		place(headPos + headFwd * R * 2.6f - headRight * R * 0.7f + headUp * R * 0.2f);

		// --- Nostrils ---
		place(headPos + headFwd * R * 2.6f + headRight * R * 0.45f + headUp * R * 0.4f);
		place(headPos + headFwd * R * 2.6f - headRight * R * 0.45f + headUp * R * 0.4f);
		place(headPos + headFwd * R * 2.4f + headRight * R * 0.55f + headUp * R * 0.5f);
		place(headPos + headFwd * R * 2.4f - headRight * R * 0.55f + headUp * R * 0.5f);

		// --- Upper jaw ---
		for (int j = 0; j < 3 && !budgetExhausted; j++)
		{
			const float zOff = 1.6f + (float)j * 0.3f;
			place(headPos + headFwd * R * zOff + headUp * R * 0.55f);
			place(headPos + headFwd * R * zOff + headUp * R * 0.55f + headRight * R * 0.5f);
			place(headPos + headFwd * R * zOff + headUp * R * 0.55f - headRight * R * 0.5f);
		}
		place(headPos + headFwd * R * 1.5f + headUp * R * 0.6f + headRight * R * 0.7f);
		place(headPos + headFwd * R * 1.5f + headUp * R * 0.6f - headRight * R * 0.7f);

		// --- Lower jaw ---
		place(headPos + headFwd * R * 2.0f - headUp * R * 0.5f);
		place(headPos + headFwd * R * 2.0f - headUp * R * 0.5f + headRight * R * 0.4f);
		place(headPos + headFwd * R * 2.0f - headUp * R * 0.5f - headRight * R * 0.4f);
		place(headPos + headFwd * R * 1.7f - headUp * R * 0.6f + headRight * R * 0.5f);
		place(headPos + headFwd * R * 1.7f - headUp * R * 0.6f - headRight * R * 0.5f);
		place(headPos + headFwd * R * 1.7f - headUp * R * 0.55f);
		place(headPos + headFwd * R * 1.3f - headUp * R * 0.75f);
		place(headPos + headFwd * R * 0.9f - headUp * R * 0.85f);

		// --- Teeth ---
		for (int tooth = 0; tooth < 4 && !budgetExhausted; tooth++)
		{
			const float tf = 1.6f + (float)tooth * 0.3f;
			place(headPos + headFwd * R * tf + headRight * R * 0.55f + headUp * R * 0.05f);
			place(headPos + headFwd * R * tf - headRight * R * 0.55f + headUp * R * 0.05f);
		}

		// --- Brow ridge ---
		place(headPos + headFwd * R * 1.2f + headUp * R * 0.9f + headRight * R * 0.7f);
		place(headPos + headFwd * R * 1.2f + headUp * R * 0.9f - headRight * R * 0.7f);
		place(headPos + headFwd * R * 1.2f + headUp * R * 0.95f);
		place(headPos + headFwd * R * 0.8f + headUp * R * 1.0f + headRight * R * 0.5f);
		place(headPos + headFwd * R * 0.8f + headUp * R * 1.0f - headRight * R * 0.5f);
		place(headPos + headFwd * R * 0.8f + headUp * R * 1.0f);

		// --- Eyes ---
		place(headPos + headFwd * R * 1.1f + headRight * R * 0.95f + headUp * R * 0.6f);
		place(headPos + headFwd * R * 1.1f - headRight * R * 0.95f + headUp * R * 0.6f);
		place(headPos + headFwd * R * 1.0f + headRight * R * 1.1f + headUp * R * 0.65f);
		place(headPos + headFwd * R * 1.0f - headRight * R * 1.1f + headUp * R * 0.65f);
		place(headPos + headFwd * R * 1.2f + headRight * R * 0.85f + headUp * R * 0.45f);
		place(headPos + headFwd * R * 1.2f - headRight * R * 0.85f + headUp * R * 0.45f);

		// --- Cheeks ---
		place(headPos + headFwd * R * 0.7f + headRight * R * 1.1f);
		place(headPos + headFwd * R * 0.7f - headRight * R * 1.1f);
		place(headPos + headFwd * R * 0.4f + headRight * R * 1.15f - headUp * R * 0.15f);
		place(headPos + headFwd * R * 0.4f - headRight * R * 1.15f - headUp * R * 0.15f);
		place(headPos + headFwd * R * 0.1f + headRight * R * 1.0f - headUp * R * 0.2f);
		place(headPos + headFwd * R * 0.1f - headRight * R * 1.0f - headUp * R * 0.2f);

		// --- Antler horns ---
		place(headPos + headRight * R * 0.7f + headUp * R * 1.0f);
		place(headPos + headRight * R * 0.8f + headUp * R * 1.4f - headFwd * R * 0.1f);
		place(headPos + headRight * R * 0.85f + headUp * R * 1.9f - headFwd * R * 0.3f);
		place(headPos + headRight * R * 0.8f + headUp * R * 2.4f - headFwd * R * 0.6f);
		place(headPos + headRight * R * 0.7f + headUp * R * 2.9f - headFwd * R * 0.9f);
		place(headPos + headRight * R * 1.1f + headUp * R * 1.8f - headFwd * R * 0.2f);
		place(headPos + headRight * R * 1.3f + headUp * R * 2.2f - headFwd * R * 0.1f);
		place(headPos - headRight * R * 0.7f + headUp * R * 1.0f);
		place(headPos - headRight * R * 0.8f + headUp * R * 1.4f - headFwd * R * 0.1f);
		place(headPos - headRight * R * 0.85f + headUp * R * 1.9f - headFwd * R * 0.3f);
		place(headPos - headRight * R * 0.8f + headUp * R * 2.4f - headFwd * R * 0.6f);
		place(headPos - headRight * R * 0.7f + headUp * R * 2.9f - headFwd * R * 0.9f);
		place(headPos - headRight * R * 1.1f + headUp * R * 1.8f - headFwd * R * 0.2f);
		place(headPos - headRight * R * 1.3f + headUp * R * 2.2f - headFwd * R * 0.1f);

		// --- Skull volume ---
		for (int h = 0; h < 10 && !budgetExhausted; h++)
		{
			const float angle = (float)h / 10.0f * 2.0f * PI;
			place(headPos + headRight * cosf(angle) * R * 0.9f + headUp * sinf(angle) * R * 0.9f);
		}
		for (int h = 0; h < 8 && !budgetExhausted; h++)
		{
			const float angle = (float)h / 8.0f * 2.0f * PI;
			place(headPos - headFwd * R * 0.3f + headRight * cosf(angle) * R * 0.8f
				+ headUp * sinf(angle) * R * 0.8f);
		}

		// --- Back of head ---
		place(headPos - headFwd * R * 0.5f + headUp * R * 0.5f);
		place(headPos - headFwd * R * 0.5f - headUp * R * 0.3f);
		place(headPos - headFwd * R * 0.7f + headUp * R * 0.3f);
		place(headPos - headFwd * R * 0.7f);

		// --- Mane ---
		for (int m = 0; m < 7 && !budgetExhausted; m++)
		{
			const float mT = (float)m * 0.12f;
			const float mSpread = 0.5f + (float)m * 0.12f;
			const float mDroop = mT * mT * 0.5f;
			place(headPos - headFwd * R * (0.3f + mT) + headRight * R * mSpread + headUp * R * (0.6f - mDroop));
			place(headPos - headFwd * R * (0.3f + mT) - headRight * R * mSpread + headUp * R * (0.6f - mDroop));
		}
		for (int m = 0; m < 4 && !budgetExhausted; m++)
		{
			const float mT = (float)m * 0.15f;
			place(headPos - headFwd * R * (0.2f + mT) + headUp * R * (1.0f - mT * 0.3f));
		}

		// --- Beard ---
		for (int b = 0; b < 5 && !budgetExhausted; b++)
		{
			const float bT = (float)b * 0.2f;
			place(headPos + headFwd * R * (0.8f - bT * 0.5f) - headUp * R * (0.85f + bT * 0.35f));
		}
		place(headPos + headFwd * R * 0.5f - headUp * R * 0.95f + headRight * R * 0.35f);
		place(headPos + headFwd * R * 0.5f - headUp * R * 0.95f - headRight * R * 0.35f);
		place(headPos + headFwd * R * 0.2f - headUp * R * 1.1f + headRight * R * 0.25f);
		place(headPos + headFwd * R * 0.2f - headUp * R * 1.1f - headRight * R * 0.25f);

		// --- Whiskers ---
		for (int w = 0; w < 4 && !budgetExhausted; w++)
		{
			const float wT = (float)w;
			const float fwdOff = 1.3f - wT * 0.25f;
			const float sideOff = 1.2f + wT * 0.35f;
			const float downOff = 0.05f + wT * 0.1f;
			place(headPos + headFwd * R * fwdOff + headRight * R * sideOff - headUp * R * downOff);
			place(headPos + headFwd * R * fwdOff - headRight * R * sideOff - headUp * R * downOff);
		}

		// --- Ear tufts ---
		place(headPos + headRight * R * 0.9f + headUp * R * 0.85f - headFwd * R * 0.2f);
		place(headPos + headRight * R * 1.1f + headUp * R * 1.0f - headFwd * R * 0.3f);
		place(headPos - headRight * R * 0.9f + headUp * R * 0.85f - headFwd * R * 0.2f);
		place(headPos - headRight * R * 1.1f + headUp * R * 1.0f - headFwd * R * 0.3f);

		if (!budgetExhausted)
			// =======================================================================
			// BODY — 12-sphere rings + dorsal fins
			// =======================================================================
		{
			const int bodyRingsPerRing = 12;
			const float bodySpacing = 0.004f;
			const uint spheresUsedSoFar = idx - startIdx;
			const uint tailBudget = 250;
			const uint bodyBudget = (activeSpheres > spheresUsedSoFar + tailBudget)
				? activeSpheres - spheresUsedSoFar - tailBudget : 0;
			const int maxBodyRings = min(70, (int)(bodyBudget / 16));
			int actualBodyRings = 0;

			for (int ring = 0; ring < maxBodyRings && !budgetExhausted; ring++)
			{
				if (idx >= startIdx + activeSpheres - tailBudget) break;

				actualBodyRings = ring + 1;
				const float ringT = headT - (float)(ring + 1) * bodySpacing * maxT;
				currentSplineParam = ringT;
				const float3 ringPos = getPos(ringT);
				const float3 ringTan = getTan(ringT);

				float3 ringRight, ringUp;
				getFrame(ringTan, ringRight, ringUp);

				const float sideWave = sinf((float)ring * waveFreq + t * speed * 20.0f) * waveAmp;
				const float upWave = sinf((float)ring * waveFreq * 0.7f + t * speed * 15.0f) * waveAmp * 0.5f;
				const float3 waveOffset = ringRight * sideWave + ringUp * upWave;

				const float taper = 1.0f - (float)ring / (float)(maxBodyRings + 1) * 0.35f;
				const float ringRadius = R * taper;

				if (!place(ringPos + waveOffset)) break;

				for (int s = 0; s < bodyRingsPerRing - 1 && !budgetExhausted; s++)
				{
					const float angle = (float)s / (float)(bodyRingsPerRing - 1) * 2.0f * PI;
					const float3 offset = ringRight * cosf(angle) * ringRadius
						+ ringUp * sinf(angle) * ringRadius;
					place(ringPos + offset + waveOffset);
				}

				// Dorsal fin every 3rd ring
				if (ring % 3 == 0 && !budgetExhausted)
				{
					const float finPhase = sinf((float)ring * 0.35f + t * speed * 4.0f);
					const float finHeight = R * taper * (1.2f + finPhase * 0.4f);
					place(ringPos + waveOffset + ringUp * (ringRadius + finHeight));
					place(ringPos + waveOffset + ringUp * (ringRadius + finHeight * 0.6f));
					place(ringPos + waveOffset + ringUp * (ringRadius + finHeight * 0.35f) + ringRight * R * 0.25f);
					place(ringPos + waveOffset + ringUp * (ringRadius + finHeight * 0.35f) - ringRight * R * 0.25f);
				}

				// Belly ridge every 4th ring
				if (ring % 4 == 0 && !budgetExhausted)
				{
					place(ringPos + waveOffset - ringUp * (ringRadius + R * taper * 0.3f));
				}
			}

			// ===================================================================
			// TAIL — smooth taper to 1 sphere
			// ===================================================================
			const float bodyEndTaper = 1.0f - (float)(actualBodyRings > 0 ? actualBodyRings - 1 : 0) / (float)(maxBodyRings + 1) * 0.35f;
			float tailT = headT - (float)(actualBodyRings)*bodySpacing * maxT;
			int tailSeg = 0;
			const int maxTailSegs = 60;
			const float tailSpacing = bodySpacing * 0.6f;

			while (!budgetExhausted && idx < startIdx + activeSpheres
				&& idx < primManager.GetSphereCount() && tailSeg < maxTailSegs)
			{
				tailT -= tailSpacing * maxT;
				currentSplineParam = tailT;
				const float3 tailPos = getPos(tailT);
				const float3 tailTan = getTan(tailT);
				float3 tr, tu;
				getFrame(tailTan, tr, tu);

				const float wave = sinf(tailT * waveFreq + t * speed * 20.0f) * waveAmp * 0.3f;

				const float tailProgress = (float)tailSeg / (float)maxTailSegs;
				const float cubicTaper = (1.0f - tailProgress);
				const float tailRadius = R * bodyEndTaper * cubicTaper * cubicTaper * cubicTaper;
				const int tailRingSize = max(1, (int)(bodyEndTaper * cubicTaper * cubicTaper * (float)bodyRingsPerRing));

				if (tailRingSize <= 1)
				{
					place(tailPos + tr * wave);
				}
				else if (tailRingSize <= 3)
				{
					place(tailPos + tr * wave);
					place(tailPos + tr * (wave + tailRadius) + tu * tailRadius * 0.5f);
					place(tailPos + tr * (wave - tailRadius) - tu * tailRadius * 0.5f);
				}
				else
				{
					place(tailPos + tr * wave);
					for (int s = 0; s < tailRingSize - 1 && !budgetExhausted; s++)
					{
						const float angle = (float)s / (float)(tailRingSize - 1) * 2.0f * PI;
						const float3 offset = tr * cosf(angle) * tailRadius
							+ tu * sinf(angle) * tailRadius;
						place(tailPos + offset + tr * wave);
					}
				}

				// Tail dorsal fin — fades over first 60%
				if (tailSeg % 3 == 0 && tailProgress < 0.6f && !budgetExhausted)
				{
					const float finFade = 1.0f - tailProgress / 0.6f;
					const float finH = R * finFade * 0.8f;
					if (finH > R * 0.05f)
					{
						place(tailPos + tr * wave + tu * (tailRadius + finH));
						if (finFade > 0.4f)
						{
							place(tailPos + tr * wave + tu * (tailRadius + finH * 0.4f) + tr * R * 0.15f);
							place(tailPos + tr * wave + tu * (tailRadius + finH * 0.4f) - tr * R * 0.15f);
						}
					}
				}

				// Tail tuft near end
				if (tailProgress > 0.85f && tailProgress < 0.98f && !budgetExhausted)
				{
					const float tuftT = (tailProgress - 0.85f) / 0.13f;
					const float tuftSpread = R * sinf(tuftT * PI) * 0.5f;
					const float tuftUp = R * sinf(tuftT * PI) * 0.4f;
					place(tailPos + tr * wave + tu * tuftUp + tr * tuftSpread);
					place(tailPos + tr * wave + tu * tuftUp - tr * tuftSpread);
					if (tuftT > 0.3f && tuftT < 0.7f)
						place(tailPos + tr * wave + tu * (tuftUp * 1.5f));
				}

				tailSeg++;
			}
		}

		// Park inactive spheres off screen
		for (uint j = idx; j < startIdx + totalSpheres && j < primManager.GetSphereCount(); j++)
			primManager.GetSphere(j).position = float3(-10.0f);
	}

	inline void SphereOrbit(
		PrimitiveManager& primManager,
		float currentTime, float start, float end,
		uint startIdx = 0, uint totalSpheres = 1000,
		float3 center = float3(0.5f, 0.5f, 0.5f),
		float minOrbitRadius = 0.05f, float maxOrbitRadius = 0.4f,
		float minSphereRadius = 0.005f, float maxSphereRadius = 0.025f,
		float convergeTime = 5.0f, float disperseTime = 5.0f,
		uint seed = 42424)
	{
		const float t = clamp((currentTime - start) / (end - start), 0.0f, 1.0f);
		const float elapsed = currentTime - start;
		const float duration = end - start;

		if (t <= 0.0f)
		{
			for (uint i = startIdx; i < startIdx + totalSpheres && i < primManager.GetSphereCount(); i++)
			{
				primManager.GetSphere(i).position = float3(-10.0f);
				primManager.GetSphere(i).radius = 0.0f;
			}
			return;
		}

		// Deterministic per-sphere RNG
		auto hash = [](uint s) -> uint {
			s ^= s >> 16;
			s *= 0x45d9f3bu;
			s ^= s >> 16;
			s *= 0x45d9f3bu;
			s ^= s >> 16;
			return s;
			};
		auto randF = [&](uint id, uint channel) -> float {
			return (float)(hash(seed + id * 13u + channel * 7919u) & 0xFFFFu) / 65535.0f;
			};

		for (uint i = 0; i < totalSpheres; i++)
		{
			const uint si = startIdx + i;
			if (si >= primManager.GetSphereCount()) break;

			Sphere& sphere = primManager.GetSphere(si);

			// --- Per-sphere fixed properties ---
			const float orbitRadius = minOrbitRadius + randF(i, 0) * (maxOrbitRadius - minOrbitRadius);
			const float sphereRadius = minSphereRadius + randF(i, 1) * (maxSphereRadius - minSphereRadius);
			const float startAngle = randF(i, 2) * 2.0f * PI;

			// Spawn direction — random angle on the horizontal plane, far out
			const float spawnAngle = randF(i, 3) * 2.0f * PI;
			const float spawnDist = maxOrbitRadius * 2.5f + randF(i, 4) * maxOrbitRadius;
			const float3 spawnPos = center + float3(cosf(spawnAngle), 0.0f, sinf(spawnAngle)) * spawnDist;

			// Speed: inner spheres slow, outer spheres fast
			const float normalizedR = (orbitRadius - minOrbitRadius) / (maxOrbitRadius - minOrbitRadius + 0.001f);
			const float orbitSpeed = 0.1f + normalizedR * 0.5f;

			// Vertical wave — each sphere has slightly different phase and amplitude
			const float waveBobAmp = 0.01f + randF(i, 5) * 0.04f;
			const float waveBobFreq = 0.3f + randF(i, 6) * 0.6f;
			const float waveBobPhase = randF(i, 7) * 2.0f * PI;

			// Stagger spawn — spread arrivals over first 60% of converge time
			const float spawnDelay = randF(i, 8) * convergeTime * 0.6f;
			const float sphereElapsed = elapsed - spawnDelay;

			if (sphereElapsed <= 0.0f)
			{
				sphere.position = float3(-10.0f);
				sphere.radius = 0.0f;
				continue;
			}

			// --- Current orbit position (flat ring, always computed) ---
			const float angle = startAngle + sphereElapsed * orbitSpeed;
			const float bobY = sinf(sphereElapsed * waveBobFreq * 2.0f * PI + waveBobPhase) * waveBobAmp;

			const float3 orbitPos = center + float3(
				cosf(angle) * orbitRadius,
				bobY,
				sinf(angle) * orbitRadius
			);

			// --- Disperse direction (fly out, opposite of spawn) ---
			const float disperseAngle = spawnAngle + PI + (randF(i, 9) - 0.5f) * 0.5f;
			const float disperseDist = spawnDist + randF(i, 10) * maxOrbitRadius;
			const float3 dispersePos = center + float3(cosf(disperseAngle), 0.0f, sinf(disperseAngle)) * disperseDist;

			// Staggered disperse — spread departures over first 60% of disperse time
			const float disperseDelay = randF(i, 11) * disperseTime * 0.6f;
			const float disperseStart = duration - disperseTime + disperseDelay;
			const float disperseElapsed = elapsed - disperseStart;

			// --- Converge phase ---
			const float convergeT = clamp(sphereElapsed / convergeTime, 0.0f, 1.0f);

			// --- Disperse phase ---
			const float disperseT = (disperseElapsed > 0.0f)
				? clamp(disperseElapsed / (disperseTime - disperseDelay), 0.0f, 1.0f) : 0.0f;

			if (disperseT >= 1.0f)
			{
				sphere.position = float3(-10.0f);
				sphere.radius = 0.0f;
				continue;
			}

			if (convergeT < 1.0f)
			{
				// Smoothstep easing — starts slow, accelerates, decelerates into orbit
				const float eased = convergeT * convergeT * (3.0f - 2.0f * convergeT);

				// Position: lerp from spawn to orbit
				const float3 pos = spawnPos + (orbitPos - spawnPos) * eased;

				// Radius: grows from 0 to full
				sphere.radius = sphereRadius * eased;
				sphere.position = pos;
			}
			else if (disperseT > 0.0f)
			{
				// Dispersing — fly out from orbit to far away, shrink
				const float eased = disperseT * disperseT * (3.0f - 2.0f * disperseT);
				const float3 pos = orbitPos + (dispersePos - orbitPos) * eased;
				sphere.radius = sphereRadius * (1.0f - eased);
				sphere.position = pos;
			}
			else
			{
				// Pure orbiting
				sphere.position = orbitPos;
				sphere.radius = sphereRadius;
			}
		}
	}
}