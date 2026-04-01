#pragma once
#include "app.h"
#include "template.h"

#include "core/ray.h"
#include "rendering/camera.h"
#include "rendering/reprojector.h"
#include "rendering/skydome.h"
#include "rendering/materials/material_manager.h"
#include "rendering/materials/material_editor.h"
#include "rendering/materials/brdf/brdf_common.h"

#include "scene/scene.h"
#include "scene/primitives/primitive_manager.h"
#include "scene/lights/light_manager.h"
#include "physics/physics_manager.h"

namespace Tmpl8::Demo
{
	class DemoRenderer
	{
	public:
		static const uint MAX_SPP = 4096;
		static const uint MAX_BOUNCES = 8;

		DemoRenderer();
		~DemoRenderer() = default;

		void Init();
		void Tick(float deltaTime, Surface* screen);
		void UI();

		void Shutdown();

		void ResetAccumulator();

		Camera camera;
		Scene scene;
		Skydome skydome;
		LightManager lightManager;

		MaterialManager matManager;
		MaterialEditor matEditor;

		PrimitiveManager primManager;
		PhysicsManager physicsManager;
		bool usePhysics = false;
		bool deterministic = false;

	private:
		uint spp = 0;
		float3* accumulator = nullptr;
		int frameNumber = 0;
		Surface* blueNoise = nullptr;
		Reprojector reprojector;
		char* skydomeName = nullptr;

		//Checker board
		int* sampleCount = nullptr;

		//Main Trace function
		float3 Trace(Ray& ray, uint& seed, float3& outHitPos, int x, int y, int frame);

		//================================================================
		// HELPER FUNCTIONS
		//================================================================
		bool HasHit(Ray& ray, HitInfo& hit, bool& lastHitWasVoxel) const;
		void ConstructRay(Ray& ray, const float3& origin, const float3& dir) const;

		//Sample sky dome
		float3 GetSkySample(const float3& dir) const;
		//Sample lights
		float3 GetEvaluateLightAndTransmission(
			const BRDF::TangentFrame& frame,
			const float3& viewDir,
			const Material& mat,
			const float3& I) const;

		//Handle material types
		bool HandleTransparent(Ray& ray, const Material& mat, const float3& I, const float3& N, float3& throughput, uint& seed) const;
		bool DemoRenderer::HandleTransparent_BlueNoise(
			Ray& ray, const Material& mat, const float3& I, const float3& N,
			float3& throughput, int x, int y, int frameIdx, int dimOffset) const;

		bool HandlePerfectMetal(Ray& ray, const Material& mat, const float3& I, const float3& N, const float3& viewDir, float3& throughput) const;

		float3 SampleBRDF(const Material& mat, const BRDF::TangentFrame& frame, const float3& viewDir, float3& throughput, uint& seed) const;
		float3 SampleBRDF_BlueNoise(
			const Material& mat, const BRDF::TangentFrame& frame,
			const float3& viewDir, float3& throughput,
			int x, int y, int frameIdx, int dimOffset) const;

		bool RussianRoulette(float3& throughput, uint& seed) const;

		//Deterministric
		bool HandleTransparent_Deterministic(
			Ray& ray, const Material& mat, const float3& I, const float3& N,
			float3& throughput) const;

		float3 SampleBRDF_Deterministic(
			const Material& mat, const BRDF::TangentFrame& frame,
			const float3& viewDir, float3& throughput) const;
	};
}