#include "demo_renderer.h"
#include "tmpl8math.h"
#include "rendering/materials/brdf/brdf.h"
#include "rendering/materials/brdf/brdf_sampling_uv.h"
#include "scene/lights/light_evaluator.h"
#include "rendering/blue_noise.h"

inline float WorldEntryDist(const Ray& ray)
{
	const float tx1 = -ray.O.x * ray.rD.x, tx2 = (1.f - ray.O.x) * ray.rD.x;
	const float ty1 = -ray.O.y * ray.rD.y, ty2 = (1.f - ray.O.y) * ray.rD.y;
	const float tz1 = -ray.O.z * ray.rD.z, tz2 = (1.f - ray.O.z) * ray.rD.z;
	const float tmin = fmaxf(fmaxf(fminf(tx1, tx2), fminf(ty1, ty2)), fminf(tz1, tz2));
	const float tmax = fminf(fminf(fmaxf(tx1, tx2), fmaxf(ty1, ty2)), fmaxf(tz1, tz2));
	return (tmax >= tmin && tmax > 0.f) ? fmaxf(tmin, 0.f) : LARGE_FLOAT;
}

namespace Tmpl8::Demo
{
	DemoRenderer::DemoRenderer()
	{
	}

	void DemoRenderer::Init()
	{
		//Material editor
		matEditor.Initialize(&matManager);

		//Accumulator
		accumulator = new float3[SCRWIDTH * SCRHEIGHT];
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
		spp = 0;

		//Checker board
		sampleCount = new int[SCRWIDTH * SCRHEIGHT];
		memset(sampleCount, 0, SCRWIDTH * SCRHEIGHT * sizeof(int));

		//Reprojection
		reprojector.Init();

		//Blue noise texture
		blueNoise = new Surface("assets/LDR_RG01_0.png");
	}

	void DemoRenderer::Tick(float deltaTime, Surface* screen)
	{
		frameNumber++;

		//Handle user input
		const bool camMoved = camera.HandleInput(deltaTime);

		//Handle physic objects
		bool physicsMoved = false;
		if (usePhysics)
		{
			physicsMoved = physicsManager.Update(scene, deltaTime * 0.3f);
			if (physicsMoved)
			{
				for (uint i = 0; i < primManager.GetSphereCount(); i++)
				{
					Sphere& s = primManager.GetSphere(i);
					if (s.physicsIndex < 0) continue;

					const float3& newPos = physicsManager.GetPhysicsObject((uint)s.physicsIndex).body.position;
					if (length(newPos - s.position) > 0.0001f)
						s.position = newPos;
				}
				primManager.BuildBVH();
			}
		}

		reprojector.Update(camMoved);
		if (reprojector.seededAccumulator && spp > 0)
		{
			memcpy(accumulator, reprojector.currentSamples, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			spp = 1;
		}

		if (camMoved || physicsMoved)
			ResetAccumulator();

#pragma omp parallel for schedule(dynamic)
		for (int ty = 0; ty < SCRHEIGHT; ty += 8)
		{
			for (int tx = 0; tx < SCRWIDTH; tx += 8)
			{
				//Tile
				for (int y = ty; y < min(ty + 8, SCRHEIGHT); y++)
				{
					for (int x = tx; x < min(tx + 8, SCRWIDTH); x++)
					{
						const int idx = x + y * SCRWIDTH;

						if (!camMoved && !physicsMoved && sampleCount[idx] >= (int)MAX_SPP)
						{
							screen->pixels[idx] = RGBF32_to_RGB8(accumulator[idx]);
							continue;
						}

						if (!deterministic)
						{
							//Checkerboard: always trace on reset, alternate after
							const bool traceThisPixel = ((x + y) & 1) == ((int)frameNumber & 1);
							if (!traceThisPixel)
							{
								screen->pixels[idx] = RGBF32_to_RGB8(accumulator[idx]);
								continue;
							}
						}

						uint seed = ((uint)(x + 1) * 805459861u)
							^ ((uint)(y + 1) * 2654435761u)
							^ ((uint)(frameNumber) * 1234567891u);

						const float2 bn0 = BlueNoiseSample(blueNoise, x, y, frameNumber, 0);

						Ray r = camera.GetPrimaryRay(
							deterministic ? (float)x : (float)x + bn0.x - 0.5f,
							deterministic ? (float)y : (float)y + bn0.y - 0.5f
						);

						float3 hitPos{};
						float3 sample = Trace(r, seed, hitPos, x, y, frameNumber);
						sample = float3(
							min(sample.x, 10.0f),
							min(sample.y, 10.0f),
							min(sample.z, 10.0f)
						);

						reprojector.newSamples[idx] = sample;
						reprojector.hitPositions[idx] = hitPos;

						sampleCount[idx]++;
						const int n = sampleCount[idx];

						float3 pixel;
						if (deterministic)
						{
							pixel = sample;
							accumulator[idx] = pixel;
						}
						else if (camMoved)
						{
							pixel = reprojector.Blend(idx, camera);
							accumulator[idx] = pixel;
						}
						else if (n == 1)
						{
							//First sample after reset replace, don't blend
							pixel = sample;
							accumulator[idx] = pixel;
							reprojector.Store(idx, pixel);
						}
						else
						{
							const float w = 1.0f / (float)n;
							pixel = sample * w + accumulator[idx] * (1.0f - w);
							accumulator[idx] = pixel;
							reprojector.Store(idx, pixel);
						}

						screen->pixels[idx] = RGBF32_to_RGB8(pixel);
					}
				}
			}
		}

		if (!camMoved) spp = min(spp + 1, MAX_SPP);
	}

	void DemoRenderer::UI()
	{
		if (ImGui::Begin("Debug info"))
		{
			static Timer timer;
			static float displayFps = 0.0f, displayDt = 0.0f, fpsHistory[60] = {};
			static int frameCount = 0, historyIndex = 0;

			frameCount++;
			if (timer.elapsed() > 0.1f)
			{
				displayFps = ImGui::GetIO().Framerate;
				displayDt = ImGui::GetIO().DeltaTime * 1000.0f;
				fpsHistory[historyIndex] = (float)frameCount / timer.elapsed();
				historyIndex = (historyIndex + 1) % 60;
				frameCount = 0;
				timer.reset();
			}

			ImGui::Text("FPS: %.0f", displayFps);
			ImGui::Text("DeltaTime: %.1fms", displayDt);
			ImGui::PlotLines("##fps", fpsHistory, 60, historyIndex, nullptr, 0.0f, 200.0f, ImVec2(200, 50));
			ImGui::Text("Samples: %.0f", static_cast<float>(spp));

			if (ImGui::CollapsingHeader("Rendering settings"))
			{
				ImGui::Checkbox("Physics", &usePhysics);
			}

			ImGui::Separator();

			if (ImGui::BeginCombo("##skydome", skydomeName, ImGuiComboFlags_HeightSmall))
			{
				if (ImGui::Selectable("Autumn field pure sky"))
				{
					skydome.Load("assets/skydomes/autumn_field_puresky_4k.hdr");
					skydomeName = "Autumn field pure sky";
					ResetAccumulator();
				}

				if (ImGui::Selectable("Gamrig"))
				{
					skydome.Load("assets/skydomes/gamrig_4k.hdr");
					skydomeName = "Gamrig";
					ResetAccumulator();
				}

				if (ImGui::Selectable("Preller drive"))
				{
					skydome.Load("assets/skydomes/preller_drive_4k.hdr");
					skydomeName = "Preller drive";
					ResetAccumulator();
				}

				if (ImGui::Selectable("Qwantani night pure sky"))
				{
					skydome.Load("assets/skydomes/qwantani_night_puresky_4k.hdr");
					skydomeName = "Qwantani night pure sky";
					ResetAccumulator();
				}

				if (ImGui::Selectable("Shanghai bund"))
				{
					skydome.Load("assets/skydomes/shanghai_bund_4k.hdr");
					skydomeName = "Shanghai bund";
					ResetAccumulator();
				}

				if (ImGui::Selectable("Cool space 4k"))
				{
					skydome.Load("assets/skydomes/volumetric-deep-space-4K.hdr");
					skydomeName = "Cool space 4k";
					ResetAccumulator();
				}

				if (ImGui::Selectable("Cool space"))
				{
					skydome.Load("assets/skydomes/volumetric-deep-space.hdr");
					skydomeName = "Cool space";
					ResetAccumulator();
				}

				if (ImGui::Selectable("AI"))
				{
					skydome.Load("assets/skydomes/skydome_4096x2048.hdr");
					skydomeName = "AI";
					ResetAccumulator();
				}

				ImGui::EndCombo();
			}

			ImGui::Separator();

			if (ImGui::CollapsingHeader("Camera properties")) {
				if (ImGui::Checkbox("Use Depth of Field##Camera", &camera.useDoF)) {
					ResetAccumulator();
				}

				if (camera.useDoF)
				{
					if (ImGui::DragFloat("Aperture Size##Camera", &camera.apertureSize, 0.001f, 0.001f, 1.0f)) {
						ResetAccumulator();
					}

					if (ImGui::DragFloat("Focus Distance##Camera", &camera.focusDistance, 0.001f, 0.001f, 1.0f)) {
						ResetAccumulator();
					}
				}
			}
		}

		if (matEditor.Draw())
		{
			ResetAccumulator();
		}
	}

	void DemoRenderer::Shutdown()
	{
		delete[] accumulator;
		accumulator = nullptr;

		delete[] sampleCount;
		sampleCount = nullptr;

		delete blueNoise;
		blueNoise = nullptr;
	}

	void DemoRenderer::ResetAccumulator()
	{
		//memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
		memset(sampleCount, 0, SCRWIDTH * SCRHEIGHT * sizeof(int));
		spp = 0;
	}

	float3 DemoRenderer::Trace(Ray& ray, uint& seed, float3& outHitPos, int x, int y, int frame)
	{
		float3 throughput = float3(1.0f);
		float3 radiance = float3(0.0f);
		bool lastHitWasVoxel = false;
		bool directLightEvaluated = false;
		outHitPos = float3(LARGE_FLOAT);

		for (int bounce = 0; bounce < MAX_BOUNCES; bounce++)
		{
			HitInfo hit;
			if (!HasHit(ray, hit, lastHitWasVoxel)) { radiance += throughput * GetSkySample(ray.D); break; }

			//return hit.normal * 0.5f + 0.5f; //debug

			//Ray values
			const float3 I = ray.O + hit.t * ray.D; //Calculate intersection point
			const float3 viewDir = -ray.D;
			const Material& mat = matManager.GetMaterial(hit.matIndex);

			//Transparent materials
			if (deterministic)
			{
				if (HandleTransparent_Deterministic(ray, mat, I, hit.normal, throughput)) {
					lastHitWasVoxel = false;
					if (bounce == 0) outHitPos = I;
					continue;
				}
			}
			else if (bounce <= 1 && blueNoise)
			{
				//Use a different dimension offset per bounce so they don't correlate
				int dimOffset = bounce * 4; //bounce 0: dims 0-3, bounce 1: dims 4-7

				if (HandleTransparent_BlueNoise(ray, mat, I, hit.normal, throughput, x, y, frame, dimOffset + 3)) {
					lastHitWasVoxel = false;
					if (bounce == 0) outHitPos = I;
					continue;
				}
			}
			else
			{
				if (HandleTransparent(ray, mat, I, hit.normal, throughput, seed)) {
					lastHitWasVoxel = false;
					continue;
				}
			}
			//Perfect metal materials
			if (HandlePerfectMetal(ray, mat, I, hit.normal, viewDir, throughput)) { continue; }

			//Build tangent frame
			BRDF::TangentFrame Tframe = BRDF::TangentFrame::FromNormal(hit.normal);

			if (!directLightEvaluated)
			{
				radiance += throughput * GetEvaluateLightAndTransmission(Tframe, viewDir, mat, I);
				outHitPos = I;
				directLightEvaluated = true;
			}

			float3 L;
			if (deterministic)
				L = SampleBRDF_Deterministic(mat, Tframe, viewDir, throughput);
			else if (bounce <= 1 && blueNoise)
			{
				int dimOffset = bounce * 4;
				L = SampleBRDF_BlueNoise(mat, Tframe, viewDir, throughput, x, y, frame, dimOffset);
			}
			else
				L = SampleBRDF(mat, Tframe, viewDir, throughput, seed);

			if (dot(L, L) == 0.0f) break; //Backface or invalid sample
			if (!deterministic && RussianRoulette(throughput, seed)) break;

			ConstructRay(ray, I + hit.normal * 0.001f, L);
		}

		return radiance;
	}

	bool DemoRenderer::HasHit(Ray& ray, HitInfo& hit, bool& lastHitWasVoxel) const
	{
		//Check primitives first
		primManager.Intersect(ray, hit);

		//Check voxel scene
		const float worldEntry = lastHitWasVoxel ? 0.f : WorldEntryDist(ray); //Check if ray is going into scene AABB
		if (worldEntry < hit.t)
		{
			const HitInfo primHit = hit;
			scene.FindNearest(ray, hit, lastHitWasVoxel);
			lastHitWasVoxel = hit.t < primHit.t;
			if (!lastHitWasVoxel)  hit = primHit;
		}

		//return if object was hit
		return hit.t < LARGE_FLOAT;
	}

	void DemoRenderer::ConstructRay(Ray& ray, const float3& origin, const float3& dir) const
	{
		//Reconstruct ray manually
		ray.O = origin;
		ray.D = dir;
		ray.rD = float3(1.0f / dir.x, 1.0f / dir.y, 1.0f / dir.z);
		ray.Dsign = float3((float)(*(uint*)&dir.x >> 31),
			(float)(*(uint*)&dir.y >> 31),
			(float)(*(uint*)&dir.z >> 31));
	}

	float3 DemoRenderer::GetSkySample(const float3& dir) const
	{
		if (skydome.IsLoaded()) return skydome.Sample(dir); //Sky dome
		else return float3(0.f, 0.f, 0.f); //Black
	}

	float3 DemoRenderer::GetEvaluateLightAndTransmission(
		const BRDF::TangentFrame& frame,
		const float3& viewDir,
		const Material& mat,
		const float3& I) const
	{
		float3 totalLight = 0.f;
		const uint lightCount = lightManager.GetCount();

		for (uint i = 0; i < lightCount; i++)
		{
			const LightSample sample = lightManager.GetSample(i, I, deterministic);
			if (!sample.valid) continue;

			float3 transmittance = 1.f;
			const float3 lightContrib = Lights::EvaluateLight(
				sample, frame, viewDir, mat, I,
				scene, primManager, matManager,
				transmittance);
			totalLight += transmittance * lightContrib;
		}

		return totalLight;
	}

	bool DemoRenderer::HandleTransparent(Ray& ray, const Material& mat, const float3& I, const float3& N, float3& throughput, uint& seed) const
	{
		if (mat.transparency <= 0.0f) return false;
		if (RandomFloat(seed) >= mat.transparency) return false;

		const bool entering = dot(ray.D, N) < 0.0f;
		const float3 outN = entering ? N : -N;
		const float n1 = entering ? 1.0f : mat.ior;
		const float n2 = entering ? mat.ior : 1.0f;
		const float eta = n1 / n2;

		//Calculate Fresnel
		const float cosTheta = fabsf(dot(ray.D, outN));
		const float fresnel = BRDF::FresnelDielectric(cosTheta, n1, n2);

		//Choose reflection or refraction
		float3 dir;
		float offset;
		if (RandomFloat(seed) > fresnel) { dir = BRDF::Refract(ray.D, outN, eta); offset = -0.001f; }
		else { dir = reflect(ray.D, outN); offset = 0.001f; }

		throughput *= mat.albedo;
		ConstructRay(ray, I + outN * offset, dir);
		return true;
	}

	bool DemoRenderer::HandleTransparent_BlueNoise(
		Ray& ray, const Material& mat, const float3& I, const float3& N,
		float3& throughput, int x, int y, int frameIdx, int dim) const
	{
		if (mat.transparency <= 0.0f) return false;

		float2 bn = BlueNoiseSample(blueNoise, x, y, frameIdx, dim);

		if (bn.x >= mat.transparency) return false;

		const bool entering = dot(ray.D, N) < 0.0f;
		const float3 outN = entering ? N : -N;
		const float n1 = entering ? 1.0f : mat.ior;
		const float n2 = entering ? mat.ior : 1.0f;
		const float eta = n1 / n2;

		const float cosTheta = fabsf(dot(ray.D, outN));
		const float fresnel = BRDF::FresnelDielectric(cosTheta, n1, n2);

		float3 dir;
		float offset;
		if (bn.y > fresnel) { dir = BRDF::Refract(ray.D, outN, eta); offset = -0.001f; }
		else { dir = reflect(ray.D, outN); offset = 0.001f; }

		throughput *= mat.albedo;
		ConstructRay(ray, I + outN * offset, dir);
		return true;
	}

	bool DemoRenderer::HandlePerfectMetal(Ray& ray, const Material& mat, const float3& I, const float3& N, const float3& viewDir, float3& throughput) const
	{
		if (mat.roughness >= 0.01f) return false;

		//Derive correct F0 based on metallic
		const float3 effectiveF0 = lerp(float3(0.04f), mat.F0, mat.metallic);
		const float3 F = BRDF::FresnelSchlick(max(0.0f, dot(viewDir, N)), effectiveF0);
		throughput *= F;

		ConstructRay(ray, I + N * 0.001f, reflect(ray.D, N));
		return true;
	}

	float3 DemoRenderer::SampleBRDF(const Material& mat, const BRDF::TangentFrame& frame, const float3& viewDir, float3& throughput, uint& seed) const
	{
		//Sample next direction
		const float specularProb = clamp(mat.metallic + (1.0f - mat.metallic) * 0.04f, 0.1f, 0.9f);

		//Decide if specular GGX or diffuse cosine sample
		const float3 L = RandomFloat(seed) < specularProb ?
			BRDF::SampleGGX(viewDir, frame, mat, seed) :
			BRDF::SampleCosineHemisphere(frame, seed);

		//Build shading context
		BRDF::ShadingContext ctx = BRDF::ShadingContext::Create(frame, viewDir, L);
		if (ctx.IsBackFace()) return float3(0.f);

		const float3 brdf = BRDF::Evaluate(ctx, mat);
		const float maxThreshold = 0.0001f;
		const float pdfGGX = max(BRDF::PDF(ctx, mat), maxThreshold);
		const float pdfCosine = max(ctx.NdotL * INVPI, maxThreshold);
		const float pdf = specularProb * pdfGGX + (1.0f - specularProb) * pdfCosine;

		//Monte Carlo estimator: BRDF * cos(theta) / PDF
		throughput *= clamp(brdf * ctx.NdotL / pdf, float3(0.0f), float3(8.0f));
		return L;
	}

	float3 DemoRenderer::SampleBRDF_BlueNoise(
		const Material& mat, const BRDF::TangentFrame& frame,
		const float3& viewDir, float3& throughput,
		int x, int y, int frameIdx, int dimOffset) const
	{
		// Full 2D sample for hemisphere direction
		float2 bnDir = BlueNoiseSample(blueNoise, x, y, frameIdx, dimOffset + 1);
		// Separate sample for the binary spec/diff choice
		float2 bnChoice = BlueNoiseSample(blueNoise, x, y, frameIdx, dimOffset + 2);

		const float specularProb = clamp(mat.metallic + (1.0f - mat.metallic) * 0.04f, 0.1f, 0.9f);

		//bnChoice.x for the decision, bnDir for the full 2D hemisphere sample
		const float3 L = bnChoice.x < specularProb ?
			BRDF::SampleGGX_FromUV(viewDir, frame, mat, bnDir) :
			BRDF::SampleCosineHemisphere_FromUV(frame, bnDir);

		BRDF::ShadingContext ctx = BRDF::ShadingContext::Create(frame, viewDir, L);
		if (ctx.IsBackFace()) return float3(0.f);

		const float3 brdf = BRDF::Evaluate(ctx, mat);
		const float maxThreshold = 0.0001f;
		const float pdfGGX = max(BRDF::PDF(ctx, mat), maxThreshold);
		const float pdfCosine = max(ctx.NdotL * INVPI, maxThreshold);
		const float pdf = specularProb * pdfGGX + (1.0f - specularProb) * pdfCosine;

		throughput *= clamp(brdf * ctx.NdotL / pdf, float3(0.0f), float3(8.0f));
		return L;
	}

	bool DemoRenderer::RussianRoulette(float3& throughput, uint& seed) const
	{
		const float p = max(throughput.x, max(throughput.y, throughput.z));
		if (p < 0.004f) return true;
		if (RandomFloat(seed) > p) return true;
		throughput /= p;
		return false;
	}

	bool DemoRenderer::HandleTransparent_Deterministic(
		Ray& ray, const Material& mat, const float3& I, const float3& N,
		float3& throughput) const
	{
		if (mat.transparency <= 0.0f) return false;

		const bool entering = dot(ray.D, N) < 0.0f;
		const float3 outN = entering ? N : -N;
		const float n1 = entering ? 1.0f : mat.ior;
		const float n2 = entering ? mat.ior : 1.0f;
		const float eta = n1 / n2;

		const float cosTheta = fabsf(dot(ray.D, outN));
		const float fresnel = BRDF::FresnelDielectric(cosTheta, n1, n2);

		//Deterministic: use fresnel as threshold (>0.5 = reflect)
		float3 dir;
		float offset;
		if (fresnel <= 0.5f)
		{
			dir = BRDF::Refract(ray.D, outN, eta);
			offset = -0.001f;
		}
		else
		{
			dir = reflect(ray.D, outN);
			offset = 0.001f;
		}

		throughput *= mat.albedo;
		ConstructRay(ray, I + outN * offset, dir);
		return true;
	}

	float3 DemoRenderer::SampleBRDF_Deterministic(
		const Material& mat, const BRDF::TangentFrame& frame,
		const float3& viewDir, float3& throughput) const
	{
		const float specularProb = clamp(
			mat.metallic + (1.0f - mat.metallic) * 0.04f, 0.1f, 0.9f);

		//Fixed UV = (0.5, 0.5) gives a deterministic hemisphere sample
		uint seed = 123456789;

		//Choose specular for metals, diffuse otherwise (deterministic threshold)
		const float3 L = specularProb >= 0.5f
			? BRDF::SampleGGX(viewDir, frame, mat, seed)
			: BRDF::SampleCosineHemisphere(frame, seed);

		BRDF::ShadingContext ctx = BRDF::ShadingContext::Create(frame, viewDir, L);
		if (ctx.IsBackFace()) return float3(0.f);

		const float3 brdf = BRDF::Evaluate(ctx, mat);
		const float maxThreshold = 0.0001f;
		const float pdfGGX = max(BRDF::PDF(ctx, mat), maxThreshold);
		const float pdfCosine = max(ctx.NdotL * INVPI, maxThreshold);
		const float pdf = specularProb * pdfGGX + (1.0f - specularProb) * pdfCosine;

		throughput *= clamp(brdf * ctx.NdotL / pdf, float3(0.0f), float3(8.0f));
		return L;
	}

}