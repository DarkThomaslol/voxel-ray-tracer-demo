#include "primitive_renderer.h"

#include "scene_loader.h"
#include "lights/directional_light.h"

#include "rendering/primitives/primitive_manager.h"

#include "brdf/brdf.h"
#include "rendering/material_manager.h"
#include "rendering/material_editor.h"
#include "lights/light_evaluator.h"

#include "skydome.h"

#include "spline.h"

//Returns world cube entry dist 0 if inside, LARGE_FLOAT on miss, skips FindNearest if farther than closest sphere
static inline float WorldEntryDist(const Ray& ray)
{
	const float tx1 = -ray.O.x * ray.rD.x, tx2 = (1.f - ray.O.x) * ray.rD.x;
	const float ty1 = -ray.O.y * ray.rD.y, ty2 = (1.f - ray.O.y) * ray.rD.y;
	const float tz1 = -ray.O.z * ray.rD.z, tz2 = (1.f - ray.O.z) * ray.rD.z;
	const float tmin = fmaxf(fmaxf(fminf(tx1, tx2), fminf(ty1, ty2)), fminf(tz1, tz2));
	const float tmax = fminf(fminf(fmaxf(tx1, tx2), fmaxf(ty1, ty2)), fmaxf(tz1, tz2));
	return (tmax >= tmin && tmax > 0.f) ? fmaxf(tmin, 0.f) : LARGE_FLOAT;
}

namespace Tmpl8::Primitives
{
	SplinePath splinePath;
	bool useSpline;

	static int spp = 0;
	const int maxspp = 512;
	const int MAX_BOUNCES = 8;

	Skydome skydome;
	char* skydomeName;

	DirectionalLight dirLight{ float3(-0.86f, -0.96f, 0.22f) };

	MaterialManager matManager;
	MaterialEditor matEditor;

	PrimitiveManager primManager;
	uint8_t sphereMatIndex = 3;
	uint sphereAmount = 10;

	void PrimitiveRenderer::Init()
	{
		splinePath.AddPoint(float3(0.1f, 0.05f, 0.1f));
		splinePath.AddPoint(float3(0.3f, 0.15f, 0.2f));
		splinePath.AddPoint(float3(0.5f, 0.05f, 0.5f));
		splinePath.AddPoint(float3(0.7f, 0.15f, 0.3f));
		splinePath.AddPoint(float3(0.9f, 0.05f, 0.8f));

		matManager.Initialize();
		matEditor.Initialize(&matManager);

		FileSceneLoader loader("assets/checkerboard.bin");
		loader.Load(scene);

		for (uint i = 0; i < sphereAmount; i++)
		{
			Sphere s;
			s.position = float3(RandomFloat(), 0.1f, RandomFloat());
			s.radius = 0.03f;
			s.SetMaterial(sphereMatIndex);
			primManager.AddSphere(s);
		}

		primManager.BuildBVH();

		accumulator = new float3[SCRWIDTH * SCRHEIGHT];
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
	}

	float3 PrimitiveRenderer::Trace(Ray& ray, uint seed)
	{
		float3 throughput = float3(1.0f);
		float3 radiance = float3(0.0f);

		bool lastHitWasVoxel = false;

		for (int bounce = 0; bounce < MAX_BOUNCES; bounce++)
		{
			HitInfo hit;
			hit.t = LARGE_FLOAT;
			const bool primitiveHit = primManager.Intersect(ray, hit);

			bool voxelHit = false;
			float voxelT = LARGE_FLOAT;

			//Check if ray is going into scene AABB
			const float worldEntry = lastHitWasVoxel ? 0.f : WorldEntryDist(ray);
			if (worldEntry < hit.t)
			{
				ray.t = hit.t;
				scene.FindNearest(ray, lastHitWasVoxel);
				voxelT = ray.t;
				voxelHit = voxelT < LARGE_FLOAT && voxelT < hit.t;
			}
			ray.t = hit.t;

			if (!primitiveHit && !voxelHit)
			{
				if (skydome.IsLoaded())
					radiance += throughput * skydome.Sample(ray.D); //Sky dome
				else
					radiance += throughput * float3(0.4f, 0.5f, 1.0f); //Color
				break;
			}

			float3 N, albedo, I;
			const float3 viewDir = -ray.D;
			uint matIndex;

			if (primitiveHit && (!voxelHit || hit.t <= voxelT))
			{
				//Closest primitive wins
				I = ray.O + hit.t * ray.D;
				N = hit.normal;
				albedo = hit.albedo;
				matIndex = hit.matIndex;
				lastHitWasVoxel = false;
			}
			else
			{
				//Voxel wins
				ray.t = voxelT; //Use saved voxelT
				I = ray.IntersectionPoint();
				N = ray.GetNormal();
				albedo = ray.GetAlbedo();
				matIndex = (uint)(ray.voxel >> 24);
				lastHitWasVoxel = true;
			}

			//Skip BRDF math if index is 0
			if (matIndex == 0)
			{
				float3 transmittance = 1.f;
				const float3 lightContrib = Lights::CalculateLightContribution(dirLight.Sample(), N, I, albedo, scene, primManager, matManager, transmittance);
				radiance += throughput * transmittance * lightContrib;
				break;
			}

			const Material& mat = matManager.GetMaterial(matIndex);

			//Transparent materials
			if (mat.transparency > 0.0f)
			{
				if (RandomFloat(seed) < mat.transparency)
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

					if (RandomFloat(seed) > fresnel) {
						//Refract
						dir = BRDF::Refract(ray.D, outN, eta);
						offset = -0.001f;
					}
					else {
						//Reflect
						dir = reflect(ray.D, outN);
						offset = 0.001f;
					}

					throughput *= mat.albedo;

					//Reconstruct ray manually
					ray.O = I + outN * offset;
					ray.D = dir;
					ray.rD = float3(1.0f / dir.x, 1.0f / dir.y, 1.0f / dir.z);
					ray.Dsign = float3((float)(*(uint*)&dir.x >> 31),
						(float)(*(uint*)&dir.y >> 31),
						(float)(*(uint*)&dir.z >> 31));
					ray.t = LARGE_FLOAT;

					//Transparency redirects the ray but doesn't land on a new surface yet
					lastHitWasVoxel = false;

					continue;
				}
			}

			//Perfect metal materials
			if (mat.roughness < 0.01f)
			{
				//Derive correct F0 based on metallic
				const float3 effectiveF0 = lerp(float3(0.04f), mat.F0, mat.metallic);
				const float3 F = BRDF::FresnelSchlick(max(0.0f, dot(viewDir, N)), effectiveF0);
				throughput *= F;
				const float3 refl = reflect(ray.D, N);

				//Reconstruct ray manually
				ray.O = I + N * 0.001f;
				ray.D = refl;
				ray.rD = float3(1.0f / refl.x, 1.0f / refl.y, 1.0f / refl.z);
				ray.Dsign = float3((float)(*(uint*)&refl.x >> 31),
					(float)(*(uint*)&refl.y >> 31),
					(float)(*(uint*)&refl.z >> 31));
				ray.t = LARGE_FLOAT;
				continue;
			}

			//Build tangent frame
			BRDF::TangentFrame frame = BRDF::TangentFrame::FromNormal(N);

			if (bounce == 0)
			{
				float3 transmittance = 1.f;
				const float3 lightContrib = Lights::EvaluateLight(dirLight.Sample(), frame, viewDir, mat, I, scene, primManager, matManager, transmittance);
				radiance += throughput * transmittance * lightContrib;
			}

			//Sample next direction
			const float specularProb = clamp(mat.metallic + (1.0f - mat.metallic) * 0.04f, 0.1f, 0.9f);

			float3 L;
			if (RandomFloat(seed) < specularProb)
			{
				//Specular GGX sample
				L = BRDF::SampleGGX(viewDir, frame, mat, seed);
			}
			else
			{
				//Diffuse cosine sample
				L = BRDF::SampleCosineHemisphere(N, seed);
			}

			//Build shading context with all dot products
			BRDF::ShadingContext ctx = BRDF::ShadingContext::Create(frame, viewDir, L);
			if (ctx.IsBackFace()) break;

			//Evaluate BRDF
			const float3 brdf = BRDF::Evaluate(ctx, mat);

			//Blend PDF from both strategies
			const float pdfGGX = max(BRDF::PDF(ctx, mat), 0.0001f);
			const float pdfCosine = max(ctx.NdotL * INVPI, 0.0001f);
			const float pdf = specularProb * pdfGGX + (1.0f - specularProb) * pdfCosine;

			//Monte Carlo estimator: BRDF * cos(theta) / PDF
			//Clamp to suppress fireflies
			const float3 weight = clamp(brdf * ctx.NdotL / pdf, float3(0.0f), float3(8.0f));
			throughput *= weight;

			//Early exit if throughput is to low
			if (throughput.x < 0.004f && throughput.y < 0.004f && throughput.z < 0.004f)
				break;

			//Trace next bounce
			//Russian roulette after bounce 3 to terminate low-contribution paths
			if (bounce > 3)
			{
				float p = max(throughput.x, max(throughput.y, throughput.z));
				if (RandomFloat(seed) > p) break;
				throughput /= p;
			}

			//Reconstruct ray manually
			ray.O = I + N * 0.001f;
			ray.D = L; //already normalized
			ray.rD = float3(1.0f / L.x, 1.0f / L.y, 1.0f / L.z);
			ray.Dsign = float3((float)(*(uint*)&L.x >> 31),
				(float)(*(uint*)&L.y >> 31),
				(float)(*(uint*)&L.z >> 31));
			ray.t = LARGE_FLOAT;
		}

		return radiance;
	}

	void PrimitiveRenderer::Tick(float deltaTime)
	{
		const float accumulatorWeight = static_cast<float>(spp) / static_cast<float>(spp + 1);
		const float newSampleWeight = 1.0f - accumulatorWeight;

#pragma omp parallel for schedule(dynamic)
		for (int y = 0; y < SCRHEIGHT; y++)
		{
			//Trace a primary ray for each pixel on the line
			for (int x = 0; x < SCRWIDTH; x++)
			{
				if (spp >= maxspp) continue; //skip trace if spp is at max

				//Per-pixel seed, +1 on all terms prevents zero seed
				//x is included so each pixel gets a unique sequence
				uint pixelSeed = ((uint)(x + 1) * 805459861u)
					^ ((uint)(y + 1) * 2654435761u)
					^ ((uint)(spp + 1) * 1234567891u);

				Ray r = camera.GetPrimaryRay(static_cast<float>(x) + RandomFloat(pixelSeed), static_cast<float>(y) + RandomFloat(pixelSeed));
				const float3 newSample = Trace(r, pixelSeed);
				float3& accumulatedPixel = accumulator[x + y * SCRWIDTH];

				//Find the average result
				const float3 finalPixel = newSample * newSampleWeight + accumulatedPixel * accumulatorWeight;
				accumulatedPixel = finalPixel;

				screen->pixels[x + y * SCRWIDTH] = RGBF32_to_RGB8(finalPixel);
			}
		}

		spp = min(spp + 1, maxspp);

		//Use spline instead of movement
		if (useSpline && splinePath.PointCount() > 0)
		{
			const float3 pos = splinePath.TickRider(deltaTime);
			const float3 forward = splinePath.RiderTangent();
			camera.camPos = pos;
			camera.camTarget = pos + forward;

			const float3 ahead = normalize(camera.camTarget - camera.camPos);
			const float3 right = normalize(cross(float3(0, 1, 0), ahead));
			const float3 up = normalize(cross(ahead, right));

			camera.topLeft = camera.camPos + 2.0f * ahead - camera.aspect * right + up;
			camera.topRight = camera.camPos + 2.0f * ahead + camera.aspect * right + up;
			camera.bottomLeft = camera.camPos + 2.0f * ahead - camera.aspect * right - up;

			ResetAccumulator();
		}
		//handle user input
		else if (camera.HandleInput(deltaTime))
		{
			ResetAccumulator();
		}
	}

	void PrimitiveRenderer::UI()
	{
		if (ImGui::Begin("Spline info"))
		{
			//Rider
			ImGui::Text("Rider");

			static float speed = splinePath.GetRiderSpeed();
			if (ImGui::SliderFloat("Speed##Spline", &speed, 0.0f, 2.0f))
				splinePath.SetRiderSpeed(speed);

			ImGui::Checkbox("Use spline##Spline", &useSpline);

			ImGui::Separator();

			//Add points
			ImGui::Text("Add Point");
			if (ImGui::Button("Add camera position"))
				splinePath.AddPoint(camera.camPos);

			static float3 manualPoint = float3(0.f);
			ImGui::DragFloat3("##ManualPoint", &manualPoint.x, 0.005f, 0.f, 1.f, "%.3f");
			ImGui::SameLine();
			if (ImGui::Button("Add##ManualPoint"))
				splinePath.AddPoint(manualPoint);

			ImGui::Separator();

			//Point list
			ImGui::Text("Control Points");
			ImGui::Text("%u point(s)", splinePath.PointCount());

			static int selectedPoint = -1;
			const float listHeight = ImGui::GetTextLineHeightWithSpacing() * 6.f;
			if (ImGui::BeginListBox("##PointList", ImVec2(-FLT_MIN, listHeight)))
			{
				for (int i = 0; i < (int)splinePath.PointCount(); ++i)
				{
					const float3& p = splinePath.GetPoint(i);
					char label[64];
					snprintf(label, sizeof(label), "[%d]  %.3f  %.3f  %.3f", i, p.x, p.y, p.z);
					if (ImGui::Selectable(label, selectedPoint == i))
						selectedPoint = i;
				}
				ImGui::EndListBox();
			}

			//Selection actions
			const bool hasSelection = selectedPoint >= 0 && selectedPoint < (int)splinePath.PointCount();

			if (!hasSelection) ImGui::BeginDisabled();

			// Edit inline
			if (hasSelection)
			{
				float3 edited = splinePath.GetPoint(selectedPoint);
				if (ImGui::DragFloat3("##EditPoint", &edited.x, 0.005f, 0.f, 1.f, "%.3f"))
				{
					splinePath.SetPoint(selectedPoint, edited);
					ResetAccumulator();
				}
				ImGui::SameLine();
				ImGui::TextDisabled("editing [%d]", selectedPoint);
			}

			//Teleport camera to selected point
			if (ImGui::Button("Go to##Point"))
			{
				camera.camPos = splinePath.GetPoint(selectedPoint);
				camera.camTarget = camera.camPos + float3(0, 0, 1);
				ResetAccumulator();
			}
			ImGui::SameLine();

			//Replace point with current camera position
			if (ImGui::Button("Set to cam##Point"))
			{
				splinePath.SetPoint(selectedPoint, camera.camPos);
				ResetAccumulator();
			}
			ImGui::SameLine();

			//Remove
			if (ImGui::Button("Remove##Point"))
			{
				splinePath.RemovePoint((uint)selectedPoint);
				selectedPoint = min(selectedPoint, (int)splinePath.PointCount() - 1);
				ResetAccumulator();
			}
			if (!hasSelection) ImGui::EndDisabled();
		}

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

				ImGui::EndCombo();
			}

			ImGui::Separator();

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

		if (ImGui::Begin("Spheres"))
		{
			ImGui::Text("Sphere amount %d", primManager.GetSphereCount());

			ImGui::Separator();

			ImGui::InputScalar("Add Amount", ImGuiDataType_U32, &sphereAmount);
			if (ImGui::Button("Add Sphere(s)"))
			{
				for (uint i = 0; i < sphereAmount; i++)
				{
					const float r = 0.005f + RandomFloat() * 0.01f;
					Sphere sphere;
					sphere.position = float3(RandomFloat(), (1.0f / WORLDSIZE) + r + RandomFloat(), RandomFloat());
					sphere.SetColor(float3(RandomFloat(), RandomFloat(), RandomFloat()));
					sphere.SetMaterial(sphereMatIndex);
					sphere.radius = r;

					primManager.AddSphere(sphere);
				}
				ResetAccumulator();
				primManager.BuildBVH();
			}
		}

		if (matEditor.Draw())
		{
			ResetAccumulator();
		}
	}

	void PrimitiveRenderer::Shutdown()
	{
		delete[] accumulator;
	}

	void PrimitiveRenderer::ResetAccumulator()
	{
		memset(accumulator, 0, SCRWIDTH * SCRHEIGHT * sizeof(float3));
		spp = 0;
	}
}