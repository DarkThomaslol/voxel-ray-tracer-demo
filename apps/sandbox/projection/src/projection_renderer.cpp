#include "projection_renderer.h"

#include "scene_loader.h"
#include "lights/directional_light.h"
#include "lights/light_evaluator.h"

#include "rendering/primitives/primitive_manager.h"
#include "rendering/material_manager.h"

namespace Tmpl8::Projection
{
	DirectionalLight dirLight{ float3(-0.86f, -0.96f, 0.22f) };

	PrimitiveManager primManager;
	MaterialManager matManager;

	void ProjectionRenderer::Init()
	{
		FileSceneLoader loader("assets/viking.bin");
		loader.Load(scene);

		accumulator = new float3[SCRWIDTH * SCRHEIGHT];
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
	}

	float3 ProjectionRenderer::Trace(Ray& ray)
	{
		scene.FindNearest(ray);
		if (ray.voxel == 0) return float3(0.4f, 0.5f, 1.0f);

		float3 N = ray.GetNormal();
		float3 I = ray.IntersectionPoint();
		float3 albedo = ray.GetAlbedo();

		float3 transmittance;
		return Lights::CalculateLightContribution(dirLight.Sample(), N, I, albedo, scene, primManager, matManager, transmittance);
	}

	static int spp = 0;
	void ProjectionRenderer::Tick(float deltaTime)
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
				float3 newSample = Trace(r);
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

	void ProjectionRenderer::UI()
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

			if (ImGui::CollapsingHeader("Directional Light")) {
				float3 direction = dirLight.GetDirection();
				if (ImGui::DragFloat3("Direction##DirectionalLight", reinterpret_cast<float*>(&direction), 0.05f, -1.0f, 1.0f)) {
					dirLight.SetDirection(direction);
					ResetAccumulator();
				}

				ImGui::Separator();

				float intensity = dirLight.GetIntensity();
				if (ImGui::SliderFloat("Intensity##DirectionalLight", &intensity, 0, 10)) {
					dirLight.SetIntensity(intensity);
					ResetAccumulator();
				}

				float3 color = dirLight.GetColor();
				if (ImGui::ColorEdit3("Color##DirectionalLight", reinterpret_cast<float*>(&color))) {
					dirLight.SetColor(color);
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
	}

	void ProjectionRenderer::Shutdown()
	{
		delete[] accumulator;
	}

	void ProjectionRenderer::ResetAccumulator()
	{
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
		spp = 0;
	}
}