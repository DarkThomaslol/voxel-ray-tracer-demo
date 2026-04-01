#include "stochastic_renderer.h"

#include "scene_loader.h"
#include "lights/directional_light.h"
#include "lights/point_light.h"
#include "lights/spot_light.h"
#include "lights/light_evaluator.h"

#include "rendering/primitives/primitive_manager.h"
#include "rendering/material_manager.h"

namespace Tmpl8::Stochastic
{
	DirectionalLight dirLight{ float3(-0.86f, -0.96f, 0.22f) };
	PointLight pointLight{float3(1,1,1)};
	SpotLight spotLight{float3(1,1,1), float3(1,1,1)};

	PrimitiveManager primManager;
	MaterialManager matManager;

	void StochasticRenderer::Init()
	{
		FileSceneLoader loader("assets/viking.bin");
		loader.Load(scene);

		accumulator = new float3[SCRWIDTH * SCRHEIGHT];
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
	}
	inline float3 RandomPointOnLight()
	{
		return float3(RandomFloat() - 1, 3, RandomFloat() - 1);
	}

	float3 StochasticRenderer::Trace(Ray& ray, int, int, int)
	{
		scene.FindNearest(ray);
		if (ray.voxel == 0) return float3(0.4f, 0.5f, 1.0f);

		float3 N = ray.GetNormal();
		float3 I = ray.IntersectionPoint();
		float3 albedo = ray.GetAlbedo();

		float3 totalLight{ 0 };

		float3 transmittance;
		totalLight += Lights::CalculateLightContribution(pointLight.Sample(I), N, I, albedo, scene, primManager, matManager, transmittance);
		totalLight += Lights::CalculateLightContribution(spotLight.Sample(I), N, I, albedo, scene, primManager, matManager, transmittance);
		totalLight += Lights::CalculateLightContribution(dirLight.Sample(), N, I, albedo, scene, primManager, matManager, transmittance);

		return totalLight;
	}

	static int spp = 1;

	void StochasticRenderer::Tick(float deltaTime)
	{
		const float scale = 1.0f / spp++;

#pragma omp parallel for schedule(dynamic)
		for (int y = 0; y < SCRHEIGHT; y++)
		{
			// trace a primary ray for each pixel on the line
			for (int x = 0; x < SCRWIDTH; x++)
			{
				Ray r = camera.GetPrimaryRay(x + RandomFloat(), y + RandomFloat());
				accumulator[x + y * SCRWIDTH] += Trace(r, 0, 0, 0);
				float3 average = accumulator[x + y * SCRWIDTH] * scale;
				screen->pixels[x + y * SCRWIDTH] = RGBF32_to_RGB8(average);
			}
		}

		// handle user input
		if (camera.HandleInput(deltaTime))
		{
			spp = 1;
			memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
		}
	}

	void StochasticRenderer::UI()
	{
		//Directional light
		if (ImGui::CollapsingHeader("Directional Light properties")) {
			float3 direction = dirLight.GetDirection();
			if (ImGui::DragFloat3("Direction##DirectionalLight", reinterpret_cast<float*>(&direction), 0.05f, -1.0f, 1.0f)) {
				dirLight.SetDirection(direction);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			ImGui::Separator();

			float3 color = dirLight.GetColor();
			if (ImGui::ColorEdit3("Color##DirectionalLight", reinterpret_cast<float*>(&color))) {
				dirLight.SetColor(color);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			float intensity = dirLight.GetIntensity();
			if (ImGui::SliderFloat("Intensity##DirectionalLight", &intensity, 0, 10)) {
				dirLight.SetIntensity(intensity);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			float softness = dirLight.GetSoftness();
			if (ImGui::SliderFloat("Softness##DirectionalLight", &softness, 0, 1)) {
				dirLight.SetSoftness(softness);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}
		}

		//Point light
		if (ImGui::CollapsingHeader("Point Light properties")) {
			float3 position = pointLight.GetPosition();
			if (ImGui::DragFloat3("Position##PointLight", reinterpret_cast<float*>(&position), 0.05f)) {
				pointLight.SetPosition(position);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			ImGui::Separator();

			float3 color = pointLight.GetColor();
			if (ImGui::ColorEdit3("Color##PointLight", reinterpret_cast<float*>(&color))) {
				pointLight.SetColor(color);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			float intensity = pointLight.GetIntensity();
			if (ImGui::SliderFloat("Intensity##PointLight", &intensity, 0, 10)) {
				pointLight.SetIntensity(intensity);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			float softness = pointLight.GetSoftness();
			if (ImGui::SliderFloat("Softness##PointLight", &softness, 0, 10)) {
				pointLight.SetSoftness(softness);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}
		}

		//Spotlight
		if (ImGui::CollapsingHeader("Spot Light properties")) {
			float3 position = spotLight.GetPosition();
			if (ImGui::DragFloat3("Position##SpotLight", reinterpret_cast<float*>(&position), 0.05f)) {
				spotLight.SetPosition(position);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			float3 direction = spotLight.GetDirection();
			if (ImGui::DragFloat3("Direction##SpotLight", reinterpret_cast<float*>(&direction), 0.05f, -1.0f, 1.0f)) {
				spotLight.SetDirection(direction);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			ImGui::Separator();

			float intensity = spotLight.GetIntensity();
			if (ImGui::SliderFloat("Intensity##SpotLight", &intensity, 0, 10)) {
				spotLight.SetIntensity(intensity);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			float3 color = spotLight.GetColor();
			if (ImGui::ColorEdit3("Color##SpotLight", reinterpret_cast<float*>(&color))) {
				spotLight.SetColor(color);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}

			ImGui::Separator();

			float angle = spotLight.GetAngle();
			if (ImGui::DragFloat("Angle##SpotLight", &angle, 0.1f, 0, 180)) {
				spotLight.SetAngle(angle);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH* SCRHEIGHT * sizeof(float3));
			}

			float softBand = spotLight.GetSoftBandRatio();
			if (ImGui::DragFloat("Soft Band Ratio##SpotLight", &softBand, 0.01f, 0, 1)) {
				spotLight.SetSoftBandRatio(softBand);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH* SCRHEIGHT * sizeof(float3));
			}

			float softness = spotLight.GetSoftness();
			if (ImGui::SliderFloat("Softness##SpotLight", &softness, 0, 10)) {
				spotLight.SetSoftness(softness);
				spp = 1;
				memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
			}
		}
	}
}
