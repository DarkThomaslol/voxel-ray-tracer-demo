#include "light_renderer.h"

#include "scene_loader.h"

#include "lights/point_light.h"
#include "lights/directional_light.h"
#include "lights/spot_light.h"

#include "lights/light_evaluator.h"

#include "rendering/primitives/primitive_manager.h"
#include "rendering/material_manager.h"

namespace Tmpl8::Lighting
{
	DirectionalLight dirLight{float3(-0.86f, -0.96f, 0.22f)};
	PointLight pointLight;
	SpotLight spotLight{float3(1), float3(1)};

	PrimitiveManager primManager;
	MaterialManager matManager;

	void LightRenderer::Init()
	{
		ProceduralSceneLoader loader;
		loader.Load(scene);
	}

	float3 LightRenderer::Trace(Ray& ray, int, int, int)
	{
		scene.FindNearest(ray);
		if (ray.voxel == 0) return { 0 }; // or a fancy sky color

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

	void LightRenderer::Tick(float deltaTime)
	{
#pragma omp parallel for schedule(dynamic)
		for (int y = 0; y < SCRHEIGHT; y++)
		{
			// trace a primary ray for each pixel on the line
			for (int x = 0; x < SCRWIDTH; x++)
			{
				Ray r = camera.GetPrimaryRay((float)x, (float)y);
				float3 pixel = Trace(r, 0, 0, 0);
				screen->pixels[x + y * SCRWIDTH] = RGBF32_to_RGB8(pixel);
			}
		}

		// handle user input
		camera.HandleInput(deltaTime);
	}

	void LightRenderer::UI()
	{
		//Point light
		if (ImGui::CollapsingHeader("Point Light properties")) {
			float3 position = pointLight.GetPosition();
			if (ImGui::DragFloat3("Position##PointLight", reinterpret_cast<float*>(&position), 0.05f)) {
				pointLight.SetPosition(position);
			}

			ImGui::Separator();

			float intensity = pointLight.GetIntensity();
			if (ImGui::SliderFloat("Intensity##PointLight", &intensity, 0, 10)) {
				pointLight.SetIntensity(intensity);
			}

			float3 color = pointLight.GetColor();
			if (ImGui::ColorEdit3("Color##PointLight", reinterpret_cast<float*>(&color))) {
				pointLight.SetColor(color);
			}
		}

		//Directional light
		if (ImGui::CollapsingHeader("Directional Light properties")) {
			float3 direction = dirLight.GetDirection();
			if (ImGui::DragFloat3("Direction##DirectionalLight", reinterpret_cast<float*>(&direction), 0.05f, -1.0f, 1.0f)) {
				dirLight.SetDirection(direction);
			}

			ImGui::Separator();

			float intensity = dirLight.GetIntensity();
			if (ImGui::SliderFloat("Intensity##DirectionalLight", &intensity, 0, 10)) {
				dirLight.SetIntensity(intensity);
			}

			float3 color = dirLight.GetColor();
			if (ImGui::ColorEdit3("Color##DirectionalLight", reinterpret_cast<float*>(&color))) {
				dirLight.SetColor(color);
			}
		}

		//Spotlight
		if (ImGui::CollapsingHeader("Spot Light properties")) {
			float3 position = spotLight.GetPosition();
			if (ImGui::DragFloat3("Position##SpotLight", reinterpret_cast<float*>(&position), 0.05f)) {
				spotLight.SetPosition(position);
			}

			float3 direction = spotLight.GetDirection();
			if (ImGui::DragFloat3("Direction##SpotLight", reinterpret_cast<float*>(&direction), 0.05f, -1.0f, 1.0f)) {
				spotLight.SetDirection(direction);
			}

			ImGui::Separator();

			float intensity = spotLight.GetIntensity();
			if (ImGui::SliderFloat("Intensity##SpotLight", &intensity, 0, 10)) {
				spotLight.SetIntensity(intensity);
			}

			float3 color = spotLight.GetColor();
			if (ImGui::ColorEdit3("Color##SpotLight", reinterpret_cast<float*>(&color))) {
				spotLight.SetColor(color);
			}

			ImGui::Separator();

			float angle = spotLight.GetAngle();
			if (ImGui::DragFloat("Angle##SpotLight", &angle, 0.1f, 0, 180)) {
				spotLight.SetAngle(angle);
			}

			float softBand = spotLight.GetSoftBandRatio();
			if (ImGui::DragFloat("Soft Band Ratio##SpotLight", &softBand, 0.01f, 0, 1)) {
				spotLight.SetSoftBandRatio(softBand);
			}
		}
	}
}
