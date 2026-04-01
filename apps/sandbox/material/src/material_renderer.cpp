#include "material_renderer.h"

#include "brdf/brdf.h"

#include <tmpl8math.cpp>

#include "rendering/material_manager.h"
#include "rendering/material_editor.h"

#include "lights/light_evaluator.h"
#include "lights/point_light.h"

#include "rendering/primitives/primitive_manager.h"

namespace Tmpl8::Materialization
{
	PointLight pointLight{ float3(0.5f, 0.5f, 0.7f) };

	MaterialManager matManager;
	MaterialEditor matEditor;

	PrimitiveManager primManager;

	void MaterialRenderer::Init()
	{
		accumulator = new float3[SCRWIDTH * SCRHEIGHT];
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));

		matManager.Initialize();
		matEditor.Initialize(&matManager);

		for (int z = 0; z < 128; z++)
			for (int y = 0; y < 128; y++)
				for (int x = 0; x < 128; x++)
					if (x < 2 || x > 125 || z > 125 || y < 2 || y > 125)
						scene.Set(x, y, z, 0x06);//x == 1 ? 0x019999bb : 0x00ffffff);
					else if (y > 30 && y < 50 && z > 50 && z < 70 && x > 20)
						if (x < 40) scene.Set(x, y, z, 0x01);
						else if (x > 55 && x < 75) scene.Set(x, y, z, 0x02);
						else if (x > 90 && x < 110) scene.Set(x, y, z, 0x03);
	}

	float3 MaterialRenderer::Trace(Ray& ray, int depth, int, int)
	{
		//Max depth
		if (depth >= 5) return float3(0.0f);

		scene.FindNearest(ray);
		if (ray.voxel == 0) return float3(0.5f, 0.6f, 1.0f);

		//Extract material index and get material
		const uint matIndex = (uint)(ray.voxel);
		const Material& mat = matManager.GetMaterial(matIndex);

		const float3 N = ray.GetNormal();
		const float3 I = ray.IntersectionPoint();
		const float3 viewDir = -ray.D;

		//Transparent materials
		if (mat.transparency > 0.0f)
		{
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

			if (RandomFloat() > fresnel && !(length(dir) < 0.01f)) {
				//Refract
				dir = BRDF::Refract(ray.D, outN, eta);
				offset = -0.001f;
			}
			else {
				//Reflect
				dir = reflect(ray.D, outN);
				offset = 0.001f;
			}

			Ray nextRay(I + outN * offset, dir);
			return mat.albedo * Trace(nextRay, depth + 1, 0, 0);
		}

		//Perfect metal materials
		if (mat.metallic > 0.9f && mat.roughness < 0.01f)
		{
			float3 R = reflect(ray.D, N);
			float3 F = BRDF::FresnelSchlick(max(0.0f, dot(viewDir, N)), mat.F0);
			Ray reflectRay(I + N * 0.001f, R);
			return F * Trace(reflectRay, depth + 1, 0, 0);
		}

		//Build tangent frame
		BRDF::TangentFrame frame = BRDF::TangentFrame::FromNormal(N);

		//Regular BRDF path (unified - handles isotropic + anisotropic)
		float3 totalRadiance = float3(0.0f);

		//Direct lighting
		float3 transmittance;
		LightSample lightSample = pointLight.Sample(I);
		totalRadiance += Lights::EvaluateLight(lightSample, frame, viewDir, mat, I, scene, primManager, matManager, transmittance);

		//Sample next ray direction
		float3 L = BRDF::SampleGGX(viewDir, frame, mat, seed);
		//Build shading context with all dot products
		BRDF::ShadingContext ctx = BRDF::ShadingContext::Create(frame, viewDir, L);

		//Check if valid
		if (!ctx.IsBackFace())
		{
			//Evaluate BRDF
			float3 brdf = BRDF::Evaluate(ctx, mat);
			float pdf = max(BRDF::PDF(ctx, mat), 0.0001f);
			//Trace next bounce
			Ray nextRay(I + N * 0.001f, L);
			float3 incoming = Trace(nextRay, depth + 1, 0, 0);
			//Monte Carlo estimator: BRDF * cos(theta) / PDF
			totalRadiance += (brdf * ctx.NdotL / pdf) * incoming;
		}

		return totalRadiance;
	}

	static int spp = 1;
	void MaterialRenderer::Tick(float deltaTime)
	{
		const float accumulatorWeight = static_cast<float>(spp) / static_cast<float>(spp + 1);
		const float newSampleWeight = 1.0f - accumulatorWeight;
		spp++;

#pragma omp parallel for schedule(dynamic)
		for (int y = 0; y < SCRHEIGHT; y++)
		{
			//Trace a primary ray for each pixel on the line
			for (int x = 0; x < SCRWIDTH; x++)
			{
				Ray r = camera.GetPrimaryRay(static_cast<float>(x) + RandomFloat(), static_cast<float>(y) + RandomFloat());
				float3 newSample = Trace(r, 0, 0, 0);
				float3& accumulatedPixel = accumulator[x + y * SCRWIDTH];

				//Find the average result
				float3 finalPixel = newSample * newSampleWeight + accumulatedPixel * accumulatorWeight;
				accumulatedPixel = finalPixel;

				screen->pixels[x + y * SCRWIDTH] = RGBF32_to_RGB8(finalPixel);
			}
		}

		spp = min(spp + 1, 512);

		// handle user input
		if (camera.HandleInput(deltaTime))
		{
			ResetAccumulator();
		}
	}

	void MaterialRenderer::UI()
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

			if (ImGui::CollapsingHeader("Point Light properties")) {
				float3 position = pointLight.GetPosition();
				if (ImGui::DragFloat3("Position##PointLight", reinterpret_cast<float*>(&position), 0.05f)) {
					pointLight.SetPosition(position);
					ResetAccumulator();
				}

				ImGui::Separator();

				float intensity = pointLight.GetIntensity();
				if (ImGui::SliderFloat("Intensity##PointLight", &intensity, 0, 10)) {
					pointLight.SetIntensity(intensity);
					ResetAccumulator();
				}

				float3 color = pointLight.GetColor();
				if (ImGui::ColorEdit3("Color##PointLight", reinterpret_cast<float*>(&color))) {
					pointLight.SetColor(color);
					ResetAccumulator();
				}
			}

			if (ImGui::CollapsingHeader("Camera properties")) {
				if (ImGui::DragFloat("Aperture Size##Camera", &camera.apertureSize, 0.001f, 0.001f, 1.0f)) {
					ResetAccumulator();
				}

				if (ImGui::DragFloat("Focus Distance##Camera", &camera.focusDistance, 0.001f, 0.001f, 1.0f)) {
					ResetAccumulator();
				}
			}
		}

		if (matEditor.Draw())
		{
			ResetAccumulator();
		}
	}

	void MaterialRenderer::Shutdown()
	{
		delete[] accumulator;
	}

	void MaterialRenderer::ResetAccumulator()
	{
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
		spp = 0;
	}

}