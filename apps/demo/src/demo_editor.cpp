#include "demo_editor.h"
#include "imgui.h"
#include "demo_special_events.h"

namespace Tmpl8::Demo
{
	const char* DemoEditor::EventTypeName(EventType type)
	{
		switch (type)
		{
		case EventType::PlayAudioClip:           return "Play Audio";
		case EventType::LoadSkydome:             return "Load Skydome";
		case EventType::ChangeCameraPosition:    return "Camera Position";
		case EventType::ChangeCameraViewDir:     return "Camera View Dir";
		case EventType::EmptyScene:              return "Empty Scene";
		case EventType::LoadScene:               return "Load Scene";
		case EventType::BuildSceneCube:          return "Build Cube";
		case EventType::BuildSceneBox:           return "Build Box";
		case EventType::BuildSceneCircleHole:    return "Build Circle Hole";
		case EventType::BuildSceneCheckerboard:  return "Build Checkerboard";
		case EventType::BuildSceneStatue:		 return "Build Statue";
		case EventType::PulseSceneVoxels:		 return "Pulse Voxels";
		case EventType::PulseSceneGrow:			 return "Grow Voxels";
		case EventType::ChangeSceneMaterials:	 return "Scene Material Change";
		case EventType::BreakSceneFloor:		 return "Break Scene floor";
		case EventType::SceneLightningStrikes:	 return "Scene Lightning";
		case EventType::ChangeLightPosition:     return "Light Position";
		case EventType::ChangeLightDirection:    return "Light Direction";
		case EventType::ChangeLightColor:        return "Light Color";
		case EventType::ChangeLightIntensity:    return "Light Intensity";
		case EventType::ChangeLightAngle:        return "Light Angle";
		case EventType::ChangeLightSoftBand:     return "Light Soft Band";
		case EventType::LightPulse:				 return "Light pulse";
		case EventType::SpotlightAnglePulse:	 return "Spot light angle pulse";
		case EventType::SpotlightCircle:		 return "Spot light circle";
		case EventType::ToggleLight:             return "Toggle Light";
		case EventType::ChangeMaterialColor:     return "Material Color";
		case EventType::ChangeMaterialF0:        return "Material F0";
		case EventType::ChangeMaterialRoughness: return "Material Roughness";
		case EventType::ChangeMaterialAnisotropy:return "Material Anisotropy";
		case EventType::ChangeMaterialMetallic:  return "Material Metallic";
		case EventType::ChangeMaterialTransparency:return "Material Transparency";
		case EventType::ChangeMaterialIOR:       return "Material IOR";
		case EventType::AddSphere:               return "Add Sphere";
		case EventType::AddSpherePhysics:        return "Add Physic Sphere";
		case EventType::SpawnSphereCloud:        return "Spawn Sphere Cloud";
		case EventType::RemoveSphere:            return "Remove Sphere";
		case EventType::ChangeSpheresMaterial:   return "Spheres Material";
		case EventType::ChangeSphereRadius:		 return "Change Sphere Radius";
		case EventType::SphereOrbit:			 return "Orbit Spheres";
		case EventType::TogglePhysics:			 return "Toggle physics";
		case EventType::MoveCameraOnSpline:      return "Camera on Spline";
		case EventType::MoveLightOnSpline:       return "Light on Spline";
		case EventType::MoveSphereOnSpline:      return "Sphere on Spline";
		case EventType::MoveSphereAmountOnSpline:return "Sphere Amount on Spline";
		case EventType::DragonOnSpline:			 return "Dragon on Spline";
		default: return "Unknown";
		}
	}

	bool DemoEditor::Draw(DemoRenderer& renderer, EventManager& eventMgr)
	{
		bool reset = false;

		// Main menu bar with panel toggles
		if (ImGui::Begin("Editor"))
		{
			ImGui::Text("Panels");
			ImGui::Checkbox("Debug Info", &showDebugInfo);
			ImGui::SameLine();
			ImGui::Checkbox("Camera", &showCamera);
			ImGui::SameLine();
			ImGui::Checkbox("Skydome", &showSkydome);

			ImGui::Checkbox("Lights", &showLights);
			ImGui::SameLine();
			ImGui::Checkbox("Materials", &showMaterials);
			ImGui::SameLine();
			ImGui::Checkbox("Spheres", &showSpheres);

			ImGui::Checkbox("Splines", &showSplines);
			ImGui::SameLine();
			ImGui::Checkbox("Events", &showEvents);
			ImGui::SameLine();
			ImGui::Checkbox("Timeline", &showTimeline);

			ImGui::Checkbox("Save/Load", &showSaveLoad);
		}
		ImGui::End();

		// Draw active panels
		if (showDebugInfo) reset |= DrawDebugInfo(renderer, eventMgr);
		if (showCamera)    reset |= DrawCamera(renderer);
		if (showSkydome)   reset |= DrawSkydome(renderer);
		if (showLights)    reset |= DrawLights(renderer);
		if (showMaterials) reset |= DrawMaterials(renderer);
		if (showSpheres)   reset |= DrawSpheres(renderer);
		if (showSplines)   reset |= DrawSplines(renderer, eventMgr);
		if (showEvents)    reset |= DrawEvents(eventMgr);
		if (showTimeline)  reset |= DrawTimeline(eventMgr);
		if (showSaveLoad)  reset |= DrawSaveLoad(renderer, eventMgr);

		return reset;
	}

	// ============================================================
	// DEBUG INFO (from renderer.UI)
	// ============================================================
	bool DemoEditor::DrawDebugInfo(DemoRenderer& renderer, EventManager& eventMgr)
	{
		if (!ImGui::Begin("Debug Info")) { ImGui::End(); return false; }

		static Timer timer;
		static float displayFps = 0.0f, displayDt = 0.0f, fpsHistory[60] = {};
		static int frameCount = 0, historyIndex = 0;

		frameCount++;
		if (timer.elapsed() > 0.1f)
		{
			displayFps = ImGui::GetIO().Framerate;
			displayDt = ImGui::GetIO().DeltaTime * 1000.0f;
			fpsHistory[historyIndex] = displayFps;
			historyIndex = (historyIndex + 1) % 60;
			frameCount = 0;
			timer.reset();
		}

		ImGui::Text("FPS: %.0f", displayFps);
		ImGui::Text("DeltaTime: %.1fms", displayDt);
		ImGui::PlotLines("##fps", fpsHistory, 60, historyIndex, nullptr, 0.0f, 200.0f, ImVec2(200, 50));

		ImGui::Checkbox("Physics", &renderer.usePhysics);

		if (ImGui::Checkbox("Deterministic (ground truth)", &renderer.deterministic))
			renderer.ResetAccumulator();

		ImGui::Text("Audio: %s", eventMgr.GetAudioPlayer().GetStatus());

		ImGui::End();
		return false;
	}

	// ============================================================
	// CAMERA (from renderer.UI)
	// ============================================================
	bool DemoEditor::DrawCamera(DemoRenderer& renderer)
	{
		bool reset = false;
		if (!ImGui::Begin("Camera")) { ImGui::End(); return false; }

		ImGui::Text("Position: %.3f %.3f %.3f",
			renderer.camera.camPos.x, renderer.camera.camPos.y, renderer.camera.camPos.z);

		if (ImGui::Checkbox("Depth of Field", &renderer.camera.useDoF))
			reset = true;

		if (renderer.camera.useDoF)
		{
			if (ImGui::DragFloat("Aperture", &renderer.camera.apertureSize, 0.001f, 0.001f, 1.0f))
				reset = true;
			if (ImGui::DragFloat("Focus Distance", &renderer.camera.focusDistance, 0.001f, 0.001f))
				reset = true;
		}

		ImGui::End();
		return reset;
	}

	// ============================================================
	// SKYDOME (from renderer.UI)
	// ============================================================
	bool DemoEditor::DrawSkydome(DemoRenderer& renderer)
	{
		bool reset = false;
		if (!ImGui::Begin("Skydome")) { ImGui::End(); return false; }

		struct SkydomeEntry { const char* name; const char* path; };
		static const SkydomeEntry skydomes[] = {
			{ "Autumn field pure sky", "assets/skydomes/autumn_field_puresky_4k.hdr" },
			{ "Gamrig",               "assets/skydomes/gamrig_4k.hdr" },
			{ "Preller drive",        "assets/skydomes/preller_drive_4k.hdr" },
			{ "Qwantani night",       "assets/skydomes/qwantani_night_puresky_4k.hdr" },
			{ "Shanghai bund",        "assets/skydomes/shanghai_bund_4k.hdr" },
			{ "Cool space 4k",        "assets/skydomes/volumetric-deep-space-4K.hdr" },
			{ "Cool space",           "assets/skydomes/volumetric-deep-space.hdr" },
			{ "AI",                   "assets/skydomes/skydome_4096x2048.hdr" },
		};

		static const char* currentName = "None";
		if (ImGui::BeginCombo("##Skydome", currentName, ImGuiComboFlags_HeightSmall))
		{
			for (const auto& entry : skydomes)
			{
				if (ImGui::Selectable(entry.name))
				{
					renderer.skydome.Load(entry.path);
					currentName = entry.name;
					reset = true;
				}
			}
			ImGui::EndCombo();
		}

		ImGui::End();
		return reset;
	}

	// ============================================================
	// TIMELINE
	// ============================================================
	bool DemoEditor::DrawTimeline(EventManager& eventMgr)
	{
		bool reset = false;
		if (!ImGui::Begin("Timeline")) { ImGui::End(); return false; }

		float time = eventMgr.GetTime();
		if (ImGui::SliderFloat("Time", &time, 0, DEMO_DURATION, "%.1fs"))
		{
			eventMgr.SetTime(time);
			reset = true;
		}

		if (ImGui::Button("Play"))  eventMgr.Play();
		ImGui::SameLine();
		if (ImGui::Button("Pause")) eventMgr.Pause();
		ImGui::SameLine();
		if (ImGui::Button("Reset")) eventMgr.Reset();
		ImGui::SameLine();
		ImGui::Text(eventMgr.IsPlaying() ? "Playing" : "Stopped");

		ImGui::End();
		return reset;
	}

	// ============================================================
	// SAVE / LOAD
	// ============================================================
	bool DemoEditor::DrawSaveLoad(DemoRenderer& renderer, EventManager& eventMgr)
	{
		if (!ImGui::Begin("Save / Load")) { ImGui::End(); return false; }

		if (ImGui::Button("Save"))
		{
			DemoState* s = new DemoState();
			GatherState(*s, renderer, eventMgr);
			SaveDemoState("demo.bin", *s);
			delete s;
		}
		ImGui::SameLine();
		if (ImGui::Button("Load"))
		{
			DemoState* s = new DemoState();
			if (LoadDemoState("demo.bin", *s))
			{
				ApplyState(*s, renderer, eventMgr);
				ImGui::End();
				return true;
			}
			delete s;
		}

		ImGui::End();
		return false;
	}

	// ============================================================
	// LIGHTS
	// ============================================================
	bool DemoEditor::DrawLights(DemoRenderer& renderer)
	{
		bool reset = false;
		if (!ImGui::Begin("Lights##Editor")) { ImGui::End(); return false; }

		const uint count = renderer.lightManager.GetCount();
		ImGui::Text("%u light(s)", count);

		if (ImGui::Button("+ Dir"))
		{
			renderer.lightManager.AddDirectionalLight(DirectionalLight{ float3(-0.86f, -0.96f, 0.22f) });
			reset = true;
		}
		ImGui::SameLine();
		if (ImGui::Button("+ Point"))
		{
			renderer.lightManager.AddPointLight(PointLight{ renderer.camera.camPos });
			reset = true;
		}
		ImGui::SameLine();
		if (ImGui::Button("+ Spot"))
		{
			renderer.lightManager.AddSpotLight(SpotLight{ renderer.camera.camPos, float3(0, -1, 0) });
			reset = true;
		}

		ImGui::Separator();

		const float listHeight = ImGui::GetTextLineHeightWithSpacing() * 6.f;
		if (ImGui::BeginListBox("##LightList", ImVec2(-FLT_MIN, listHeight)))
		{
			for (uint i = 0; i < count; i++)
			{
				char label[64];
				snprintf(label, sizeof(label), "[%d] Light", i);
				if (ImGui::Selectable(label, selectedLight == (int)i))
					selectedLight = (int)i;
			}
			ImGui::EndListBox();
		}

		const bool hasSel = selectedLight >= 0 && selectedLight < (int)count;
		if (!hasSel) ImGui::BeginDisabled();

		if (hasSel)
		{
			const uint idx = (uint)selectedLight;

			bool enabled = renderer.lightManager.GetEnabled(idx);
			if (ImGui::Checkbox("Enabled", &enabled))
			{
				renderer.lightManager.SetEnabled(idx, enabled);
				reset = true;
			}

			float3 pos = renderer.lightManager.GetPosition(idx);
			if (ImGui::DragFloat3("Position##Light", &pos.x, 0.01f))
			{
				renderer.lightManager.SetPosition(idx, pos);
				reset = true;
			}

			if (ImGui::Button("Set to camera##Light"))
			{
				renderer.lightManager.SetPosition(idx, renderer.camera.camPos);
				reset = true;
			}

			float3 dir = renderer.lightManager.GetDirection(idx);
			if (ImGui::DragFloat3("Direction##Light", &dir.x, 0.01f, -1.f, 1.f))
			{
				renderer.lightManager.SetDirection(idx, dir);
				reset = true;
			}

			float3 col = renderer.lightManager.GetColor(idx);
			if (ImGui::ColorEdit3("Color##Light", &col.x))
			{
				renderer.lightManager.SetColor(idx, col);
				reset = true;
			}

			float intensity = renderer.lightManager.GetIntensity(idx);
			if (ImGui::DragFloat("Intensity##Light", &intensity, 0, 10))
			{
				renderer.lightManager.SetIntensity(idx, intensity);
				reset = true;
			}

			float angle = renderer.lightManager.GetAngle(idx);
			if (ImGui::DragFloat("Angle##Light", &angle, 0.1f, 0, 180))
			{
				renderer.lightManager.SetAngle(idx, angle);
				reset = true;
			}

			float softBand = renderer.lightManager.GetSoftBandRatio(idx);
			if (ImGui::DragFloat("Soft Band##Light", &softBand, 0.01f, 0, 1))
			{
				renderer.lightManager.SetSoftBandRatio(idx, softBand);
				reset = true;
			}

			ImGui::Separator();
			if (ImGui::Button("Remove##Light"))
			{
				renderer.lightManager.RemoveLight(idx);
				selectedLight = -1;
				reset = true;
			}
		}

		if (!hasSel) ImGui::EndDisabled();

		ImGui::End();
		return reset;
	}

	// ============================================================
	// MATERIALS
	// ============================================================
	bool DemoEditor::DrawMaterials(DemoRenderer& renderer)
	{
		bool reset = false;
		if (!ImGui::Begin("Materials##Editor")) { ImGui::End(); return false; }

		const uint count = renderer.matManager.GetMaterialCount();
		ImGui::Text("%u material(s)", count);

		if (ImGui::Button("+ Material"))
		{
			Material m;
			m.albedo = float3(0.8f);
			m.roughness = 0.5f;
			m.metallic = 0.0f;
			m.transparency = 0.0f;
			m.ior = 1.5f;
			renderer.matManager.AddMaterial(m);
		}

		ImGui::Separator();

		static int selectedMat = 0;
		const float listHeight = ImGui::GetTextLineHeightWithSpacing() * 6.f;
		if (ImGui::BeginListBox("##MatList", ImVec2(-FLT_MIN, listHeight)))
		{
			for (uint i = 0; i < count; i++)
			{
				char label[64];
				snprintf(label, sizeof(label), "[%d] Material", i);
				if (ImGui::Selectable(label, selectedMat == (int)i))
					selectedMat = (int)i;
			}
			ImGui::EndListBox();
		}

		if (selectedMat >= 0 && selectedMat < (int)count)
		{
			Material mat = renderer.matManager.GetMaterial((uint)selectedMat);

			float col[3] = { mat.albedo.x, mat.albedo.y, mat.albedo.z };
			if (ImGui::ColorEdit3("Albedo##Mat", col))
			{
				mat.albedo = float3(col[0], col[1], col[2]);
				reset = true;
			}

			if (ImGui::SliderFloat("Roughness##Mat", &mat.roughness, 0, 1)) reset = true;
			if (ImGui::SliderFloat("Metallic##Mat", &mat.metallic, 0, 1)) reset = true;

			if (mat.metallic > 0.5f)
			{
				float f0[3] = { mat.F0.x, mat.F0.y, mat.F0.z };
				if (ImGui::ColorEdit3("F0##Mat", f0))
				{
					mat.F0 = float3(f0[0], f0[1], f0[2]);
					reset = true;
				}
			}

			if (ImGui::SliderFloat("Anisotropy##Mat", &mat.anisotropy, -1, 1)) reset = true;
			if (ImGui::SliderFloat("Transparency##Mat", &mat.transparency, 0, 1)) reset = true;

			if (mat.transparency > 0.01f)
			{
				if (ImGui::SliderFloat("IOR##Mat", &mat.ior, 1.0f, 2.5f)) reset = true;
			}

			if (reset)
				renderer.matManager.UpdateMaterial((uint)selectedMat, mat);
		}

		if (selectedMat > 0)
		{
			if (ImGui::Button("Remove##Mat"))
			{
				renderer.matManager.RemoveMaterial((uint)selectedMat);
				selectedMat = min(selectedMat, (int)renderer.matManager.GetMaterialCount() - 1);
				reset = true;
			}
			ImGui::SameLine();
			ImGui::TextDisabled("(shifts higher indices!)");
		}

		ImGui::End();
		return reset;
	}

	// ============================================================
	// SPHERES
	// ============================================================
	bool DemoEditor::DrawSpheres(DemoRenderer& renderer)
	{
		bool reset = false;
		if (!ImGui::Begin("Spheres##Editor")) { ImGui::End(); return false; }

		const uint count = renderer.primManager.GetSphereCount();
		ImGui::Text("%u sphere(s)", count);

		static float newRadius = 0.03f;
		static int newMatIdx = 1;
		static float newColor[3] = { 1, 0, 0 };

		if (ImGui::Button("+ Sphere at camera"))
		{
			Sphere s;
			s.position = renderer.camera.camPos;
			s.radius = newRadius;
			s.SetMaterial((uint8_t)newMatIdx);
			s.SetColor(float3(newColor[0], newColor[1], newColor[2]));
			renderer.primManager.AddSphere(s);
			renderer.primManager.BuildBVH();
			reset = true;
		}

		if (ImGui::Button("+ Sphere with Physics"))
		{
			Sphere s;
			s.position = renderer.camera.camPos;
			s.radius = newRadius;
			s.SetMaterial((uint8_t)newMatIdx);
			s.SetColor(float3(newColor[0], newColor[1], newColor[2]));

			PhysicsObject obj;
			obj.body.position = s.position;
			obj.body.velocity = float3(0);
			obj.radius = s.radius;
			s.physicsIndex = (int)renderer.physicsManager.GetPhysicsObjectCount();
			renderer.physicsManager.AddPhysicsObject(obj);

			renderer.primManager.AddSphere(s);
			renderer.primManager.BuildBVH();
			reset = true;
		}

		ImGui::DragFloat("Radius##NewSphere", &newRadius, 0.001f, 0.001f, 0.5f);
		ImGui::DragInt("Material##NewSphere", &newMatIdx, 0.1f, 0, 255);
		ImGui::ColorEdit3("Color##NewSphere", newColor);

		ImGui::Separator();

		const float listHeight = ImGui::GetTextLineHeightWithSpacing() * 6.f;
		if (ImGui::BeginListBox("##SphereList", ImVec2(-FLT_MIN, listHeight)))
		{
			for (uint i = 0; i < count; i++)
			{
				const Sphere& s = renderer.primManager.GetSphere(i);
				char label[96];
				snprintf(label, sizeof(label), "[%d] (%.2f, %.2f, %.2f) r=%.3f",
					i, s.position.x, s.position.y, s.position.z, s.radius);
				if (ImGui::Selectable(label, selectedSphere == (int)i))
					selectedSphere = (int)i;
			}
			ImGui::EndListBox();
		}

		const bool hasSel = selectedSphere >= 0 && selectedSphere < (int)count;
		if (!hasSel) ImGui::BeginDisabled();

		if (hasSel)
		{
			Sphere& s = renderer.primManager.GetSphere((uint)selectedSphere);

			if (ImGui::DragFloat3("Position##Sphere", &s.position.x, 0.005f))
			{
				renderer.primManager.BuildBVH();
				reset = true;
			}

			if (ImGui::Button("Set to camera##Sphere"))
			{
				s.position = renderer.camera.camPos;
				renderer.primManager.BuildBVH();
				reset = true;
			}

			if (ImGui::DragFloat("Radius##Sphere", &s.radius, 0.001f, 0.001f, 0.5f))
			{
				renderer.primManager.BuildBVH();
				reset = true;
			}

			int matIdx = (int)s.GetMaterial();
			if (ImGui::DragInt("Material##Sphere", &matIdx, 0.1f, 0, 255))
			{
				s.SetMaterial((uint8_t)matIdx);
				reset = true;
			}

			float3 c = s.GetColor();
			float col[3] = { c.x, c.y, c.z };
			if (ImGui::ColorEdit3("Color##Sphere", col))
			{
				s.SetColor(float3(col[0], col[1], col[2]));
				reset = true;
			}

			ImGui::Separator();
			if (ImGui::Button("Go to##Sphere"))
			{
				renderer.camera.camPos = s.position + float3(0, 0.1f, -0.1f);
				renderer.camera.camTarget = s.position;
				reset = true;
			}
			ImGui::SameLine();
			if (ImGui::Button("Remove##Sphere"))
			{
				// Only remove physics if this sphere has one
				if (s.physicsIndex >= 0)
				{
					renderer.physicsManager.RemovePhysicsObject((uint)s.physicsIndex);

					// Fix indices on remaining spheres
					for (uint i = 0; i < renderer.primManager.GetSphereCount(); i++)
					{
						Sphere& other = renderer.primManager.GetSphere(i);
						if (other.physicsIndex > s.physicsIndex)
							other.physicsIndex--;
					}
				}

				renderer.primManager.RemoveSphere((uint)selectedSphere);
				renderer.primManager.BuildBVH();
				selectedSphere = min(selectedSphere, (int)renderer.primManager.GetSphereCount() - 1);
				reset = true;
			}
		}

		if (!hasSel) ImGui::EndDisabled();

		ImGui::End();
		return reset;
	}

	// ============================================================
	// SPLINES
	// ============================================================
	bool DemoEditor::DrawSplines(DemoRenderer& renderer, EventManager& eventMgr)
	{
		bool reset = false;
		if (!ImGui::Begin("Splines##Editor")) { ImGui::End(); return false; }

		const uint count = eventMgr.GetSplineCount();
		ImGui::Text("%u spline(s)", count);

		if (ImGui::CollapsingHeader("Generate Spline"))
		{
			static float orbitRadius = 0.4f;
			static float orbitMinY = 0.2f;
			static float orbitMaxY = 0.8f;
			static int orbitLoops = 2;
			static int orbitWaves = 3;
			static int orbitPoints = 32;
			static float3 orbitStart = float3(0.9f, 0.5f, 0.5f);

			ImGui::Text("Orbit");
			ImGui::DragFloat("Radius##Orbit", &orbitRadius, 0.01f, 0.1f, 10.0f);
			ImGui::DragFloat("Min Y##Orbit", &orbitMinY, 0.01f, -10.0f, 10.0f);
			ImGui::DragFloat("Max Y##Orbit", &orbitMaxY, 0.01f, -10.0f, 10.0f);
			ImGui::DragInt("Loops##Orbit", &orbitLoops, 0.1f, 1, 10);
			ImGui::DragInt("Waves/Loop##Orbit", &orbitWaves, 0.1f, 1, 10);
			ImGui::DragInt("Points/Loop##Orbit", &orbitPoints, 0.5f, 8, 64);
			ImGui::DragFloat3("Start Pos##Orbit", &orbitStart.x, 0.01f, 0.0f, 1.0f);
			if (ImGui::Button("Start from camera##Orbit"))
				orbitStart = renderer.camera.camPos;

			if (ImGui::Button("Create Orbit##Spline"))
			{
				SplinePath orbit = CreateOrbitSpline(
					float3(0.5f), orbitRadius, orbitMinY, orbitMaxY,
					orbitLoops, orbitWaves, orbitPoints);
				eventMgr.AddSpline(orbit);
			}

			ImGui::Separator();

			static float wanderRadius = 0.4f;
			static int wanderPoints = 48;
			static int wanderSeed = 12345;
			static float3 wanderStart = float3(0.5f, 0.9f, 0.5f);

			ImGui::Text("Sphere Wander");
			ImGui::DragFloat("Radius##Wander", &wanderRadius, 0.01f, 0.1f, 10.0f);
			ImGui::DragInt("Points##Wander", &wanderPoints, 0.5f, 12, 128);
			ImGui::DragInt("Seed##Wander", &wanderSeed, 1.0f, 0, 99999);
			ImGui::DragFloat3("Start Pos##Wander", &wanderStart.x, 0.01f, 0.0f, 1.0f);
			if (ImGui::Button("Start from camera##Wander"))
				wanderStart = renderer.camera.camPos;

			if (ImGui::Button("Create Wander##Spline"))
			{
				SplinePath wander = CreateSphereWanderSpline(float3(0.5f), wanderRadius, wanderPoints, wanderStart, (uint)wanderSeed);
				eventMgr.AddSpline(wander);
			}
		}

		if (ImGui::Button("+ New Spline"))
		{
			SplinePath empty;
			eventMgr.AddSpline(empty);
		}

		ImGui::Separator();

		const float listHeight = ImGui::GetTextLineHeightWithSpacing() * 4.f;
		if (ImGui::BeginListBox("##SplineList", ImVec2(-FLT_MIN, listHeight)))
		{
			for (uint i = 0; i < count; i++)
			{
				char label[64];
				snprintf(label, sizeof(label), "[%d] %u pts",
					i, eventMgr.GetSplines()[i].PointCount());
				if (ImGui::Selectable(label, selectedSpline == (int)i))
				{
					selectedSpline = (int)i;
					selectedSplinePoint = -1;
				}
			}
			ImGui::EndListBox();
		}

		const bool hasSel = selectedSpline >= 0 && selectedSpline < (int)count;
		if (!hasSel) { ImGui::End(); return reset; }

		SplinePath& spline = const_cast<SplinePath&>(eventMgr.GetSplines()[selectedSpline]);

		ImGui::Separator();
		ImGui::Text("Spline [%d]", selectedSpline);

		if (ImGui::Button("+ Camera Pos"))
		{
			spline.AddPoint(renderer.camera.camPos);
			reset = true;
		}
		ImGui::SameLine();

		static float3 manualPt = float3(0.5f);
		if (ImGui::Button("+ Manual"))
		{
			spline.AddPoint(manualPt);
			reset = true;
		}
		ImGui::DragFloat3("##ManualPtSpline", &manualPt.x, 0.005f, 0.f, 1.f);

		const uint ptCount = spline.PointCount();
		const float ptListHeight = ImGui::GetTextLineHeightWithSpacing() * 5.f;
		if (ImGui::BeginListBox("##PointList", ImVec2(-FLT_MIN, ptListHeight)))
		{
			for (int i = 0; i < (int)ptCount; i++)
			{
				const float3& p = spline.GetPoint(i);
				char label[80];
				snprintf(label, sizeof(label), "[%d] %.3f %.3f %.3f", i, p.x, p.y, p.z);
				if (ImGui::Selectable(label, selectedSplinePoint == i))
					selectedSplinePoint = i;
			}
			ImGui::EndListBox();
		}

		const bool hasPtSel = selectedSplinePoint >= 0 && selectedSplinePoint < (int)ptCount;
		if (!hasPtSel) ImGui::BeginDisabled();

		if (hasPtSel)
		{
			float3 edited = spline.GetPoint(selectedSplinePoint);
			if (ImGui::DragFloat3("##EditPt", &edited.x, 0.005f, 0.f, 1.f))
			{
				spline.SetPoint(selectedSplinePoint, edited);
				reset = true;
			}

			if (ImGui::Button("Set to cam##Pt"))
			{
				spline.SetPoint(selectedSplinePoint, renderer.camera.camPos);
				reset = true;
			}
			ImGui::SameLine();
			if (ImGui::Button("Go to##Pt"))
			{
				renderer.camera.camPos = spline.GetPoint(selectedSplinePoint);
				renderer.camera.camTarget = renderer.camera.camPos + float3(0, 0, 1);
				reset = true;
			}
			ImGui::SameLine();
			if (selectedSplinePoint > 0 && ImGui::Button("Up##Pt"))
			{
				spline.SwapPoints(selectedSplinePoint, selectedSplinePoint - 1);
				selectedSplinePoint--;
				reset = true;
			}
			ImGui::SameLine();
			if (selectedSplinePoint < (int)ptCount - 1 && ImGui::Button("Down##Pt"))
			{
				spline.SwapPoints(selectedSplinePoint, selectedSplinePoint + 1);
				selectedSplinePoint++;
				reset = true;
			}
			ImGui::SameLine();
			if (ImGui::Button("Remove##Pt"))
			{
				spline.RemovePoint((uint)selectedSplinePoint);
				selectedSplinePoint = min(selectedSplinePoint, (int)spline.PointCount() - 1);
				reset = true;
			}
		}

		if (!hasPtSel) ImGui::EndDisabled();

		ImGui::Separator();
		if (ImGui::Button("Remove Spline"))
		{
			eventMgr.RemoveSpline((uint)selectedSpline);
			selectedSpline = -1;
			selectedSplinePoint = -1;
		}

		ImGui::End();
		return reset;
	}

	// ============================================================
	// EVENTS
	// ============================================================
	bool DemoEditor::DrawEvents(EventManager& eventMgr)
	{
		bool reset = false;
		if (!ImGui::Begin("Events##Editor")) { ImGui::End(); return false; }

		const uint count = eventMgr.GetEventCount();
		ImGui::Text("%u event(s)", count);

		if (ImGui::CollapsingHeader("Add Event"))
		{
			static EventType newType = EventType::LoadSkydome;
			static float newStart = 0.f;
			static float newStop = 5.f;
			static bool newLerp = false;
			static uint newTarget = 0;
			static uint newSplineIdx = 0;
			static float newFloat = 1.f;
			static float newFloat2 = 1.f;
			static float3 newVec3 = float3(1.f);
			static char newString[256] = "";

			if (ImGui::BeginCombo("Type##NewEvt", EventTypeName(newType)))
			{
				for (int t = 0; t <= (int)EventType::COUNT - 1; t++)
				{
					EventType et = (EventType)t;
					if (ImGui::Selectable(EventTypeName(et), newType == et))
						newType = et;
				}
				ImGui::EndCombo();
			}

			ImGui::DragFloat("Start##NewEvt", &newStart, 0.1f, 0, DEMO_DURATION);
			ImGui::DragFloat("Stop##NewEvt", &newStop, 0.1f, 0, DEMO_DURATION);
			ImGui::Checkbox("Lerp##NewEvt", &newLerp);

			ImGui::DragScalar("Target Index##NewEvt", ImGuiDataType_U32, &newTarget, 0.1f);
			ImGui::DragScalar("Spline Index##NewEvt", ImGuiDataType_U32, &newSplineIdx, 0.1f);
			ImGui::DragFloat("Float Value##NewEvt", &newFloat, 0.01f);
			ImGui::DragFloat("Float 2 Value##NewEvt", &newFloat, 0.01f);
			ImGui::DragFloat3("Vec3 Value##NewEvt", &newVec3.x, 0.01f);
			ImGui::InputText("String##NewEvt", newString, sizeof(newString));

			if (ImGui::Button("Add##NewEvt"))
			{
				Event e = {};
				e.type = newType;
				e.StartTime = newStart;
				e.StopTime = newStop;
				e.lerp = newLerp;
				e.targetIndex = newTarget;
				e.splineIndex = newSplineIdx;
				e.floatValue = newFloat;
				e.floatValue2 = newFloat2;
				e.vec3Value = newVec3;
				strncpy_s(e.stringValue, newString, _TRUNCATE);
				eventMgr.AddEvent(e);
			}
		}

		ImGui::Separator();

		const float listHeight = ImGui::GetTextLineHeightWithSpacing() * 8.f;
		if (ImGui::BeginListBox("##EventList", ImVec2(-FLT_MIN, listHeight)))
		{
			const Event* events = eventMgr.GetEvents();
			for (uint i = 0; i < count; i++)
			{
				char label[128];
				snprintf(label, sizeof(label), "[%d] %.1f-%.1fs %s (t:%u)",
					i, events[i].StartTime, events[i].StopTime,
					EventTypeName(events[i].type), events[i].targetIndex);
				if (ImGui::Selectable(label, selectedEvent == (int)i))
					selectedEvent = (int)i;
			}
			ImGui::EndListBox();
		}

		const bool hasSel = selectedEvent >= 0 && selectedEvent < (int)count;
		if (!hasSel) ImGui::BeginDisabled();

		if (hasSel)
		{
			Event* events = const_cast<Event*>(eventMgr.GetEvents());
			Event& evt = events[selectedEvent];

			ImGui::Text("Editing event [%d]", selectedEvent);
			if (ImGui::BeginCombo("Type##NewEvt", EventTypeName(evt.type)))
			{
				for (int t = 0; t <= (int)EventType::COUNT - 1; t++)
				{
					EventType et = (EventType)t;
					if (ImGui::Selectable(EventTypeName(et), evt.type == et))
						evt.type = et;
				}
				ImGui::EndCombo();
			}

			if (ImGui::DragFloat("Start##EditEvt", &evt.StartTime, 0.1f, 0, DEMO_DURATION))
				reset = true;
			if (ImGui::DragFloat("Stop##EditEvt", &evt.StopTime, 0.1f, 0, DEMO_DURATION))
				reset = true;
			ImGui::Checkbox("Lerp##EditEvt", &evt.lerp);

			ImGui::DragScalar("Target##EditEvt", ImGuiDataType_U32, &evt.targetIndex, 0.1f);
			ImGui::DragScalar("Spline##EditEvt", ImGuiDataType_U32, &evt.splineIndex, 0.1f);
			ImGui::DragFloat("Float##EditEvt", &evt.floatValue, 0.01f);
			ImGui::DragFloat("Float 2##EditEvt", &evt.floatValue2, 0.01f);
			ImGui::DragFloat3("Vec3##EditEvt", &evt.vec3Value.x, 0.01f);
			ImGui::InputText("String##EditEvt", evt.stringValue, sizeof(evt.stringValue));

			ImGui::Separator();

			if (ImGui::Button("Jump to##Evt"))
			{
				eventMgr.SetTime(evt.StartTime);
				reset = true;
			}
			ImGui::SameLine();
			if (ImGui::Button("Duplicate##Evt"))
			{
				Event copy = evt;
				copy.fired = false;
				eventMgr.AddEvent(copy);
			}
			ImGui::SameLine();
			if (ImGui::Button("Remove##Evt"))
			{
				eventMgr.RemoveEvent((uint)selectedEvent);
				selectedEvent = min(selectedEvent, (int)eventMgr.GetEventCount() - 1);
			}
		}

		if (!hasSel) ImGui::EndDisabled();

		ImGui::End();
		return reset;
	}
}