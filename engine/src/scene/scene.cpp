#include "template.h"
#include "scene/scene.h"
#include "core/sampling.h"

__forceinline float intersect_cube(Ray& ray, uint& axis)
{
	//Branchless slab method by Tavian Barnes
	const float tx1 = -ray.O.x * ray.rD.x, tx2 = (1 - ray.O.x) * ray.rD.x;
	float tmin = min(tx1, tx2), tmax = max(tx1, tx2);

	const float ty1 = -ray.O.y * ray.rD.y, ty2 = (1 - ray.O.y) * ray.rD.y;
	float ty = min(ty1, ty2);
	tmin = max(tmin, ty);
	tmax = min(tmax, max(ty1, ty2));

	const float tz1 = -ray.O.z * ray.rD.z, tz2 = (1 - ray.O.z) * ray.rD.z;
	float tz = min(tz1, tz2);
	tmin = max(tmin, tz);
	tmax = min(tmax, max(tz1, tz2));

	//Record which axis the ray entered on (used for normal calculation later)
	if (tmin == tz) axis = 2;
	else if (tmin == ty) axis = 1;

	return (tmax >= tmin && tmin > 0) ? tmin : LARGE_FLOAT;
}

__forceinline bool point_in_cube(const float3& pos)
{
	return pos.x >= 0 && pos.y >= 0 && pos.z >= 0 &&
		pos.x <= 1 && pos.y <= 1 && pos.z <= 1;
}

__forceinline float3 GetVoxelNormal(const float3& Dsign, uint axis)
{
	//Return the voxel normal at the nearest intersection
	const float3 sign = Dsign * 2.0f - 1.0f;
	return float3(
		axis == 0 ? sign.x : 0.f,
		axis == 1 ? sign.y : 0.f,
		axis == 2 ? sign.z : 0.f
	);
}

namespace Tmpl8
{
	Scene::Scene()
	{
		map = (BrickMap*)MALLOC64(sizeof(BrickMap));
		memset(map, 0, sizeof(BrickMap));
		map->brickCount = 0;
	}

	Scene::~Scene()
	{
		if (map) { FREE64(map); map = nullptr; }
	}

	void Scene::Set(const uint x, const uint y, const uint z, const uint8_t v)
	{
		//Find which brick this voxel belongs to
		const uint bx = x >> 3, by = y >> 3, bz = z >> 3;
		const uint outerIdx = bx + by * GRIDSIZE + bz * GRIDSIZE2;
		uint& gridVal = map->grid[outerIdx];
		if (!(gridVal & 1)) //Allocate a new brick if this slot has no pointer yet
		{
			if (map->brickCount >= GRIDSIZE3) return;
			const uint brickIndex = map->brickCount++;
			gridVal = (brickIndex << 1) | 1; //Store pointer with flag
		}

		//Extract brick index from bits
		const uint brickIndex = gridVal >> 1;
		//Find local position inside the brick 
		const uint lx = x & 7, ly = y & 7, lz = z & 7;
		//Store voxel data
		map->bricks[brickIndex].voxel[lx + ly * BRICKSIZE + lz * BRICKSIZE2] = v;

		//Set the bit for this outer cell.
		map->SetOccupied(outerIdx);
	}

	uint8_t Scene::Get(const uint x, const uint y, const uint z) const
	{
		const uint bx = x >> 3, by = y >> 3, bz = z >> 3;
		const uint gridVal = map->grid[bx + by * GRIDSIZE + bz * GRIDSIZE2];
		if (!(gridVal & 1)) return 0;
		const uint brickIndex = gridVal >> 1;
		const uint lx = x & 7, ly = y & 7, lz = z & 7;
		return map->bricks[brickIndex].voxel[lx + ly * BRICKSIZE + lz * BRICKSIZE2];
	}

	//Amanatides & Woo algorithm setup
	bool Scene::Setup3DDDA(Ray& ray, DDAState& state, bool& isInside, bool startedInGrid) const
	{
		state.t = 0.f;
		uint axis = 0;

		if (!startedInGrid)
		{
			//If the ray starts outside the world find where it enters
			if (!point_in_cube(ray.O))
			{
				state.t = intersect_cube(ray, axis);
				if (state.t > 1e33f) return false;
				isInside = false;
			}
			else
			{
				// Started inside the cube — check if we're also inside a solid voxel.
				const uint cx = min(static_cast<uint>(ray.O.x * WORLDSIZE), static_cast<uint>(WORLDSIZE - 1));
				const uint cy = min(static_cast<uint>(ray.O.y * WORLDSIZE), static_cast<uint>(WORLDSIZE - 1));
				const uint cz = min(static_cast<uint>(ray.O.z * WORLDSIZE), static_cast<uint>(WORLDSIZE - 1));
				isInside = Get(cx, cy, cz) != 0;
			}
		}
		else
		{
			//Bounce ray from a voxel surface skip intersect_cube and the Get() solid-check entirely
			isInside = false;
		}

		state.step = make_int3(1.0f - ray.Dsign * 2.0f);

		//Small nudge (0.00005) avoids landing exactly on a grid boundary
		const float3 posInGrid = (float)GRIDSIZE * (ray.O + (state.t + 0.00005f) * ray.D);
		const float3 gridPlanes = (ceilf(posInGrid) - ray.Dsign) * CELLSIZE;
		const int3 P = clamp(make_int3(posInGrid), 0, GRIDSIZE - 1);

		state.X = P.x; state.Y = P.y; state.Z = P.z;
		state.tdelta = CELLSIZE * float3(state.step) * ray.rD;
		state.tmax = (gridPlanes - ray.O) * ray.rD;
		state.axis = axis;

		return true;
	}

	bool Scene::StepDDA(DDAState& state, uint& axis) const
	{
		if (state.tmax.x < state.tmax.y)
		{
			if (state.tmax.x < state.tmax.z)
			{
				state.t = state.tmax.x; state.X += state.step.x; axis = 0;
				if (state.X >= GRIDSIZE) return false;
				state.tmax.x += state.tdelta.x;
			}
			else
			{
				state.t = state.tmax.z; state.Z += state.step.z; axis = 2;
				if (state.Z >= GRIDSIZE) return false;
				state.tmax.z += state.tdelta.z;
			}
		}
		else
		{
			if (state.tmax.y < state.tmax.z)
			{
				state.t = state.tmax.y; state.Y += state.step.y; axis = 1;
				if (state.Y >= GRIDSIZE) return false;
				state.tmax.y += state.tdelta.y;
			}
			else
			{
				state.t = state.tmax.z; state.Z += state.step.z; axis = 2;
				if (state.Z >= GRIDSIZE) return false;
				state.tmax.z += state.tdelta.z;
			}
		}

		return true;
	}

	__forceinline Scene::DDAState Scene::SetupInnerDDA(
		const Ray& ray,
		const float3& brickOrigin,
		const float entryT,
		const uint outerAxis,
		const int3& step,
		const float3& tdelta) const
	{
		//Nudge entry point to avoid landing exactly on brick boundary
		const float3 entryPoint = ray.O + (entryT + 0.00005f) * ray.D;

		//Setup inner DDA state
		const float3 posInBrick = VOXELS_PER_UNIT * (entryPoint - brickOrigin);
		const uint3 P = clamp(make_uint3(posInBrick), 0u, BRICKSIZE - 1u);

		const float3 gridPlanes = (ceilf(posInBrick) - ray.Dsign) * INNER_CELL_SIZE;
		const float3 tmax = (gridPlanes + brickOrigin - ray.O) * ray.rD;

		return { step, P.x, P.y, P.z, entryT, tdelta, tmax, outerAxis };
	}

	__forceinline bool Scene::StepInnerDDA(DDAState& state) const
	{
		if (state.tmax.x < state.tmax.y)
		{
			if (state.tmax.x < state.tmax.z)
			{
				state.t = state.tmax.x; state.X += state.step.x; state.axis = 0;
				if (state.X >= BRICKSIZE) return false;
				state.tmax.x += state.tdelta.x;
			}
			else
			{
				state.t = state.tmax.z; state.Z += state.step.z; state.axis = 2;
				if (state.Z >= BRICKSIZE) return false;
				state.tmax.z += state.tdelta.z;
			}
		}
		else
		{
			if (state.tmax.y < state.tmax.z)
			{
				state.t = state.tmax.y; state.Y += state.step.y; state.axis = 1;
				if (state.Y >= BRICKSIZE) return false;
				state.tmax.y += state.tdelta.y;
			}
			else
			{
				state.t = state.tmax.z; state.Z += state.step.z; state.axis = 2;
				if (state.Z >= BRICKSIZE) return false;
				state.tmax.z += state.tdelta.z;
			}
		}

		return true;
	}

	bool Scene::StepBrickNearest(
		Ray& ray,
		HitInfo& hit,
		const uint brickIdx,
		const float3 brickOrigin,
		const float entryT,
		uint& axis,
		const int3& step,
		const float3& tdelta,
		bool insideMode) const
	{
		DDAState s = SetupInnerDDA(ray, brickOrigin, entryT, axis, step, tdelta);
		const uint8_t* voxels = map->bricks[brickIdx].voxel;

		//Precompute index deltas: stepping in X adds 1, Y adds 8, Z adds 64
		const int idxStepX = step.x;
		const int idxStepY = step.y * BRICKSIZE;
		const int idxStepZ = step.z * BRICKSIZE2;
		int idx = (int)s.X + (int)s.Y * BRICKSIZE + (int)s.Z * BRICKSIZE2;

		if (!insideMode)
		{
			//Normal mode: stop on the first solid voxel
			while (true)
			{
				const uint8_t v = voxels[idx];
				if (v)
				{
					hit.matIndex = v;
					hit.t = s.t;
					hit.normal = GetVoxelNormal(ray.Dsign, s.axis);
					axis = s.axis;
					return true;
				}

				//Original branchy inner DDA step with incremental index
				if (s.tmax.x < s.tmax.y)
				{
					if (s.tmax.x < s.tmax.z)
					{
						s.t = s.tmax.x; s.X += s.step.x; s.axis = 0; idx += idxStepX;
						if (s.X >= BRICKSIZE) return false;
						s.tmax.x += s.tdelta.x;
					}
					else
					{
						s.t = s.tmax.z; s.Z += s.step.z; s.axis = 2; idx += idxStepZ;
						if (s.Z >= BRICKSIZE) return false;
						s.tmax.z += s.tdelta.z;
					}
				}
				else
				{
					if (s.tmax.y < s.tmax.z)
					{
						s.t = s.tmax.y; s.Y += s.step.y; s.axis = 1; idx += idxStepY;
						if (s.Y >= BRICKSIZE) return false;
						s.tmax.y += s.tdelta.y;
					}
					else
					{
						s.t = s.tmax.z; s.Z += s.step.z; s.axis = 2; idx += idxStepZ;
						if (s.Z >= BRICKSIZE) return false;
						s.tmax.z += s.tdelta.z;
					}
				}
			}
		}
		else
		{
			//Inside mode: ray started inside solid step until we exit it
			uint8_t lastVoxel = voxels[s.X + s.Y * BRICKSIZE + s.Z * BRICKSIZE2];
			while (true)
			{
				//Inlined inner DDA step with incremental index
				if (s.tmax.x < s.tmax.y)
				{
					if (s.tmax.x < s.tmax.z)
					{
						s.t = s.tmax.x; s.X += s.step.x; s.axis = 0; idx += idxStepX;
						if (s.X >= BRICKSIZE)
						{
							hit.matIndex = lastVoxel; hit.t = s.t;
							hit.normal = -GetVoxelNormal(ray.Dsign, s.axis); axis = s.axis;
							return false;
						}
						s.tmax.x += s.tdelta.x;
					}
					else
					{
						s.t = s.tmax.z; s.Z += s.step.z; s.axis = 2; idx += idxStepZ;
						if (s.Z >= BRICKSIZE)
						{
							hit.matIndex = lastVoxel; hit.t = s.t;
							hit.normal = -GetVoxelNormal(ray.Dsign, s.axis); axis = s.axis;
							return false;
						}
						s.tmax.z += s.tdelta.z;
					}
				}
				else
				{
					if (s.tmax.y < s.tmax.z)
					{
						s.t = s.tmax.y; s.Y += s.step.y; s.axis = 1; idx += idxStepY;
						if (s.Y >= BRICKSIZE)
						{
							hit.matIndex = lastVoxel; hit.t = s.t;
							hit.normal = -GetVoxelNormal(ray.Dsign, s.axis); axis = s.axis;
							return false;
						}
						s.tmax.y += s.tdelta.y;
					}
					else
					{
						s.t = s.tmax.z; s.Z += s.step.z; s.axis = 2; idx += idxStepZ;
						if (s.Z >= BRICKSIZE)
						{
							hit.matIndex = lastVoxel; hit.t = s.t;
							hit.normal = -GetVoxelNormal(ray.Dsign, s.axis); axis = s.axis;
							return false;
						}
						s.tmax.z += s.tdelta.z;
					}
				}

				const uint8_t v = voxels[idx];
				if (!v)
				{
					hit.matIndex = lastVoxel; hit.t = s.t;
					hit.normal = -GetVoxelNormal(ray.Dsign, s.axis); axis = s.axis;
					return true;
				}
				lastVoxel = v;
			}
		}
	}

	static __forceinline bool GetBrickInfo(
		const BrickMap* map,
		const uint X, const uint Y, const uint Z,
		uint& brickIdx,
		float3& brickOrigin)
	{
		const uint outerIdx = X + Y * GRIDSIZE + Z * GRIDSIZE2;
		if (!map->IsOccupied(outerIdx)) return false;
		const uint gridVal = map->grid[outerIdx];
		if (!(gridVal & 1)) return false;
		brickIdx = gridVal >> 1;
		brickOrigin = float3((float)X, (float)Y, (float)Z) * BRICK_WORLD_SIZE;
		return true;
	}

	void Scene::FindNearest(Ray& ray, HitInfo& hit, bool startedInGrid) const
	{
		const float3 originalO = ray.O;
		ray.O = originalO + EPSILON * ray.D; //Nudge origin to avoid self-intersection

		DDAState s;
		bool isInside;
		if (!Setup3DDDA(ray, s, isInside, startedInGrid)) { ray.O = originalO; return; }

		//Precompute once per ray
		const int3 step = s.step;
		const float3 tdelta = INNER_CELL_SIZE * float3(step) * ray.rD;

		uint axis = s.axis;
		uint brickIdx;
		float3 brickOrigin;

		if (isInside)
		{
			//Ray started inside a solid voxel step until exit
			uint8_t lastVoxel = 0;
			while (true)
			{
				if (GetBrickInfo(map, s.X, s.Y, s.Z, brickIdx, brickOrigin))
				{
					if (StepBrickNearest(ray, hit, brickIdx, brickOrigin, s.t, axis, step, tdelta, true))
					{
						ray.O = originalO;
						return;
					}
					lastVoxel = hit.matIndex;
				}
				else
				{
					hit.matIndex = lastVoxel; hit.t = s.t;
					hit.normal = -GetVoxelNormal(ray.Dsign, axis);
					ray.O = originalO;
					return;
				}
				//Step to next brick
				if (!StepDDA(s, axis)) break;
			}
			hit.t = LARGE_FLOAT;
			ray.O = originalO;
			return;
		}

		while (true)
		{
			const uint outerIdx = s.X + s.Y * GRIDSIZE + s.Z * GRIDSIZE2;
			if (map->IsWordEmpty(outerIdx))
			{
				//Skip until we leave the current 32-cell world or exit the grid.
				while (map->IsWordEmpty((s.X + s.Y * GRIDSIZE + s.Z * GRIDSIZE2)))
					if (!StepDDA(s, axis)) { ray.O = originalO; return; }
			}

			if (s.t >= hit.t) { ray.O = originalO; return; } //If ray.t was pre-set to a sphere hit distance stop as soon as the outer DDA advances past it
			if (GetBrickInfo(map, s.X, s.Y, s.Z, brickIdx, brickOrigin))
			{
				if (StepBrickNearest(ray, hit, brickIdx, brickOrigin, s.t, axis, step, tdelta, false)) { ray.O = originalO; return; }
			}
			if (!StepDDA(s, axis)) { ray.O = originalO; return; }
		}
	}

	bool Scene::IsOccluded(Ray& ray, float maxDist, const MaterialManager& matManager, float3& transmittance) const
	{
		const float3 originalO = ray.O;
		ray.O = originalO + EPSILON * ray.D;
		maxDist -= EPSILON * 2.0f; //Shrink range slightly to avoid hitting the light itself

		DDAState outerS;
		bool isInside;
		if (!Setup3DDDA(ray, outerS, isInside)) { ray.O = originalO; return false; }

		//Precompute once per ray
		const int3 step = outerS.step;
		const float3 tdelta = INNER_CELL_SIZE * float3(step) * ray.rD;

		uint axis = outerS.axis;
		uint brickIdx;
		float3 brickOrigin;

		//Outer loop: step brick by brick to find a one that contains voxels
		float prevT = outerS.t;
		while (outerS.t < maxDist)
		{
			const uint outerIdx = outerS.X + outerS.Y * GRIDSIZE + outerS.Z * GRIDSIZE2;
			if (map->IsWordEmpty(outerIdx))
			{
				while (map->IsWordEmpty(outerS.X + outerS.Y * GRIDSIZE + outerS.Z * GRIDSIZE2))
					if (!StepDDA(outerS, axis)) { ray.O = originalO; return false; }
				continue;
			}

			if (GetBrickInfo(map, outerS.X, outerS.Y, outerS.Z, brickIdx, brickOrigin))
			{
				DDAState innerS = SetupInnerDDA(ray, brickOrigin, outerS.t, axis, step, tdelta);
				const uint8_t* voxels = map->bricks[brickIdx].voxel;
				do {
					uint8_t v = voxels[innerS.X + innerS.Y * BRICKSIZE + innerS.Z * BRICKSIZE2];
					if (v)
					{
						Material mat = matManager.GetMaterial(v);
						if (mat.transparency <= 0) { ray.O = originalO; return true; }

						const float segmentLength = innerS.t - prevT;
						ApplyBeerLambert(transmittance, mat.albedo, mat.transparency, segmentLength);
						prevT = innerS.t;

						if (transmittance.x < EPSILON &&
							transmittance.y < EPSILON &&
							transmittance.z < EPSILON) {
							ray.O = originalO; return true;
						}
					}
					else prevT = innerS.t;
				} while (StepInnerDDA(innerS));
			}
			if (!StepDDA(outerS, axis)) { ray.O = originalO; return false; }
		}
		ray.O = originalO;
		return false;
	}
}