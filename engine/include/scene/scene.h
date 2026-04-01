#pragma once

//High level settings
#define WORLDSIZE 128 //Must be power of 2. Warning: max 512 for a 512x512x512x4 bytes = 512MB world!

//Derived world constants
#define WORLDSIZE2	(WORLDSIZE*WORLDSIZE)
#define WORLDSIZE3	(WORLDSIZE*WORLDSIZE*WORLDSIZE)

//Brick dimensions
#define BRICKSIZE   8
#define BRICKSIZE2  (BRICKSIZE * BRICKSIZE)
#define BRICKSIZE3  (BRICKSIZE * BRICKSIZE * BRICKSIZE)

//Top-level grid dimensions
#define GRIDSIZE    (WORLDSIZE / BRICKSIZE)
#define GRIDSIZE2   (GRIDSIZE * GRIDSIZE)
#define GRIDSIZE3   (GRIDSIZE * GRIDSIZE * GRIDSIZE)

#define CELLSIZE	(1.0f / GRIDSIZE)
#define EPSILON		0.00001f

//Precomputed world-space sizes used on traversal path
constexpr float BRICK_WORLD_SIZE = 1.0f / GRIDSIZE; //world-space side length of one top-level grid cell
constexpr float INNER_CELL_SIZE = 1.0f / WORLDSIZE; //world-space side length of one voxel
constexpr float VOXELS_PER_UNIT = static_cast<float>(WORLDSIZE); //converts a world-space delta into voxel coords inside a brick

#include "core/ray.h"
#include "core/hit_info.h"
#include "rendering/materials/material_manager.h"

namespace Tmpl8
{
	//Brick stores 8x8x8 voxels as uint8_t values
	struct Brick
	{
		//Voxel data = material ID
		uint8_t voxel[BRICKSIZE3];
	};

	//Two-level grid structure
	struct BrickMap
	{
		uint32_t grid[GRIDSIZE3];
		Brick bricks[GRIDSIZE3];
		uint32_t brickCount = 0;

		//1-bit per grid cell: set when the cell has a brick
		//At ~128 bytes it stays in L1 cache, letting the DDA skip 32 empty cells at once
		//Much faster than checking grid[] directly (~64KB, doesn't fit in L1)
		uint32_t occupancy[GRIDSIZE3 / 32 + 1] = {};

		void SetOccupied(uint32_t idx)
		{
			occupancy[idx >> 5] |= (1u << (idx & 31));
		}
		void ClearOccupied(uint32_t idx)
		{
			occupancy[idx >> 5] &= ~(1u << (idx & 31));
		}
		bool IsOccupied(uint32_t idx) const
		{
			return (occupancy[idx >> 5] >> (idx & 31)) & 1u;
		}
		//Returns true if the entire 32-cell word containing idx is empty
		//Used to skip whole runs of empty outer cells in one branch
		bool IsWordEmpty(uint32_t idx) const
		{
			return occupancy[idx >> 5] == 0;
		}
	};

	class Scene
	{
	public:
		struct DDAState
		{
			int3 step;
			uint X, Y, Z;
			float t;
			float3 tdelta;
			float3 tmax;
			uint axis;
		};

		Scene();
		~Scene();

		void FindNearest(Ray& ray, HitInfo& hit, bool startedInGrid = false) const;
		bool IsOccluded(Ray& ray, float maxDist, const MaterialManager& matManager, float3& transmittance) const;

		void Set(const uint x, const uint y, const uint z, const uint8_t v);
		uint8_t Get(const uint x, const uint y, const uint z) const;

		BrickMap* map;

	private:
		//Outer DDA
		bool Setup3DDDA(Ray& ray, DDAState& state, bool& isInside, bool startedInGrid = false) const;
		bool StepDDA(DDAState& state, uint& axis) const;

		//Inner DDA
		DDAState SetupInnerDDA(
			const Ray& ray, 
			const float3& brickOrigin,
			const float entryT,
			const uint outerAxis,
			const int3& step,
			const float3& tdelta) const;
		bool StepInnerDDA(DDAState& state) const;

		//Step the brick
		bool StepBrickNearest(
			Ray& ray, 
			HitInfo& hit,
			const uint brickIdx,
			const float3 brickOrigin,
			const float entryT,
			uint& axis,
			const int3& step,
			const float3& tdelta,
			bool insideMode) const;
	};

}
