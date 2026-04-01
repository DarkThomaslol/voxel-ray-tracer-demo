#include "demo_eventsystem.h"
#include "scene/scene_loader.h"
#include "demo_special_events.h"

namespace Tmpl8::Demo
{
	EventManager::EventManager()
	{
		audioPlayer.Init();
		audioPlayer.SetVolume(1.0f);
	}

	void EventManager::AddSpline(const SplinePath& path)
	{
		if (splineCount >= MAX_SPLINES) return;
		splines[splineCount++] = path;
	}

	void EventManager::RemoveSpline(uint index)
	{
		if (index >= splineCount) return;
		for (uint i = index; i < splineCount - 1; i++)
			splines[i] = splines[i + 1];
		splineCount--;
	}

	void EventManager::AddEvent(const Event& e)
	{
		if (eventCount >= MAX_EVENTS) return;
		events[eventCount++] = e;
		SortEvents();
	}

	void EventManager::RemoveEvent(uint index)
	{
		if (index >= eventCount) return;
		for (uint i = index; i < eventCount - 1; i++)
			events[i] = events[i + 1];
		eventCount--;
	}

	void EventManager::LoadEvents(const Event* src, uint count)
	{
		eventCount = min(count, MAX_EVENTS);
		memcpy(events, src, eventCount * sizeof(Event));
		SortEvents();
		Reset();
	}

	void EventManager::Reset()
	{
		currentTime = 0.0f;
		for (uint i = 0; i < eventCount; i++)
			events[i].fired = false;

		if (audioPlayer.IsPlaying()) audioPlayer.Stop();
	}

	void EventManager::Tick(float deltaTime, DemoRenderer& renderer)
	{
		if (!playing) return;

		currentTime += deltaTime;
		if (currentTime > DEMO_DURATION)
		{
			if (loop) Reset();
			else { playing = false; return; }

			if (audioPlayer.IsPlaying()) audioPlayer.Stop();
		}

		bool needsReset = false;
		bool needsBVH = false;

		//One-shot events (no time range just a trigger point)
		for (uint i = 0; i < eventCount; i++)
		{
			Event& evt = events[i];
			if (evt.fired) continue;
			if (evt.StartTime > currentTime) continue;

			switch (evt.type)
			{
			case EventType::PlayAudioClip:
				audioPlayer.Play(evt.stringValue);
				break;
			case EventType::LoadSkydome:
				renderer.skydome.Load(evt.stringValue);
				needsReset = true;
				break;
			case EventType::AddSphere:
			{
				Sphere s;
				s.position = evt.vec3Value;
				s.radius = evt.floatValue;
				s.SetMaterial((uint8_t)evt.targetIndex);
				renderer.primManager.AddSphere(s);
				needsBVH = true;
				break;
			}
			case EventType::AddSpherePhysics:
			{
				Sphere s;
				s.position = evt.vec3Value;
				s.radius = evt.floatValue;
				s.SetMaterial((uint8_t)evt.targetIndex);

				PhysicsObject obj;
				obj.body.position = s.position;
				obj.body.velocity = float3(
					RandomFloat() > 0.5f ? RandomFloat() : -RandomFloat(), 
					1, 
					RandomFloat() > 0.5f ? RandomFloat() : -RandomFloat());
				obj.radius = s.radius;
				s.physicsIndex = (int)renderer.physicsManager.GetPhysicsObjectCount();

				renderer.physicsManager.AddPhysicsObject(obj);
				renderer.primManager.AddSphere(s);
				needsBVH = true;
				break;
			}
			case EventType::SpawnSphereCloud:
			{
				const int count = evt.splineIndex;
				const float radius = evt.floatValue;
				const uint8_t mat = (uint8_t)evt.targetIndex;
				const float3 center = evt.vec3Value;
				const float spread = evt.floatValue2; //how spread out from center

				for (int j = 0; j < count; j++)
				{
					Sphere s;
					s.position = float3(
						center.x + (RandomFloat() - 0.5f) * spread,
						center.y + (RandomFloat() - 0.5f) * spread,
						center.z + (RandomFloat() - 0.5f) * spread
					);
					s.radius = radius;
					s.SetMaterial(mat);
					renderer.primManager.AddSphere(s);
				}
				needsBVH = true;
				break;
			}
			case EventType::RemoveSphere:
			{
				Sphere& s = renderer.primManager.GetSphere((uint)evt.targetIndex);
				if (s.physicsIndex >= 0)
				{
					renderer.physicsManager.RemovePhysicsObject((uint)s.physicsIndex);
					for (uint j = 0; j < renderer.primManager.GetSphereCount(); j++)
					{
						Sphere& other = renderer.primManager.GetSphere(j);
						if (other.physicsIndex > s.physicsIndex)
							other.physicsIndex--;
					}
				}
				renderer.primManager.RemoveSphere((uint)evt.targetIndex);
				needsBVH = true;
				break;
			}
			case EventType::ChangeSpheresMaterial:
			{
				const uint startIdx = evt.targetIndex;
				const uint count = evt.splineIndex;
				const uint8_t matIndex = (uint8_t)evt.floatValue;
				for (uint j = startIdx; j < startIdx + count && j < renderer.primManager.GetSphereCount(); j++)
				{
					renderer.primManager.GetSphere(j).SetMaterial(matIndex);
				}
				needsReset = true;
				break;
			}
			case EventType::TogglePhysics:
				renderer.usePhysics = !renderer.usePhysics;
				break;
			case EventType::ToggleLight:
				renderer.lightManager.Toggle(evt.targetIndex);
				needsReset = true;
				break;
			case EventType::EmptyScene:
				EmptyScene(renderer.scene);
				needsReset = true;
				break;
			case EventType::LoadScene:
			{
				FileSceneLoader loader(evt.stringValue);
				loader.Load(renderer.scene);
				needsReset = true;
				break;
			}
			case EventType::BuildSceneBox:
				BuildSceneBox(renderer.scene, (uint8_t)evt.targetIndex);
				needsReset = true;
				break;
			default:
				break;
			}

			//Mark fired
			if (!IsRangeEvent(evt.type))
				evt.fired = true;
		}

		//Range events (active between StartTime and StopTime)
		for (uint i = 0; i < eventCount; i++)
		{
			const Event& evt = events[i];
			if (currentTime < evt.StartTime || currentTime > evt.StopTime) continue;

			const float t = (currentTime - evt.StartTime) / (evt.StopTime - evt.StartTime);

			switch (evt.type)
			{
			//Spline movement 
			case EventType::MoveCameraOnSpline:
			{
				const float maxT = (float)(splines[evt.splineIndex].PointCount() - 1);
				const float splineT = t * maxT;
				const float3 pos = splines[evt.splineIndex].Evaluate(splineT);
				SetCameraLookAt(renderer.camera, pos, evt.vec3Value);
				needsReset = true;
				break;
			}
			case EventType::MoveLightOnSpline:
			{
				const float maxT = (float)(splines[evt.splineIndex].PointCount() - 1);
				const float3 pos = splines[evt.splineIndex].Evaluate(t * maxT);
				renderer.lightManager.SetPosition(evt.targetIndex, pos);
				renderer.lightManager.SetDirection(evt.targetIndex, GetDirectionTo(pos, evt.vec3Value));
				needsReset = true;
				break;
			}
			case EventType::MoveSphereOnSpline:
			{
				const float maxT = (float)(splines[evt.splineIndex].PointCount() - 1);
				renderer.primManager.GetSphere(evt.targetIndex).position = splines[evt.splineIndex].Evaluate(t * maxT);
				needsBVH = true;
				break;
			}

			case EventType::MoveSphereAmountOnSpline:
			{
				const SplinePath& spline = splines[evt.splineIndex];
				const float maxT = (float)(spline.PointCount() - 1);
				const float spacing = evt.floatValue2;
				const uint startIdx = evt.targetIndex;
				const uint count = (uint)evt.floatValue;
				const float3 spread = evt.vec3Value;

				const float totalDelay = (float)(count - 1) * spacing;
				const float traverseTime = 1.0f - totalDelay;

				if (traverseTime <= 0.01f) break;

				for (uint j = startIdx; j < startIdx + count && j < renderer.primManager.GetSphereCount(); j++)
				{
					const float3 offset = float3(
						(RandomFloat() - 0.5f) * spread.x,
						(RandomFloat() - 0.5f) * spread.y,
						(RandomFloat() - 0.5f) * spread.z
					);

					const float delay = (float)(j - startIdx) * spacing;
					const float localT = (t - delay) / traverseTime;

					if (localT <= 0.0f) continue;
					if (localT >= 1.0f)
					{
						renderer.primManager.GetSphere(j).position = spline.Evaluate(maxT) + offset;
						continue;
					}

					const float splineT = localT * maxT;
					renderer.primManager.GetSphere(j).position = spline.Evaluate(splineT) + offset;
				}
				needsBVH = true;
				break;
			}
			case EventType::DragonOnSpline:
			{
				SphereDragonOnSpline(
					renderer.primManager, splines[evt.splineIndex],
					currentTime, evt.StartTime, evt.StopTime,
					evt.targetIndex,		//first sphere index
					(uint)evt.floatValue,	//total sphere count
					evt.floatValue2,		//body radius
					evt.vec3Value.x,		//speed
					evt.vec3Value.y,		//wave amplitude
					evt.vec3Value.z);		//wave frequency
				needsBVH = true;
				break;
			}

			//Lerped property changes
			case EventType::ChangeLightColor:
			{
				if (evt.lerp)
				{
					float3 current = renderer.lightManager.GetColor(evt.targetIndex);
					renderer.lightManager.SetColor(evt.targetIndex, lerp(current, evt.vec3Value, t));
				}
				else
					renderer.lightManager.SetColor(evt.targetIndex, evt.vec3Value);
				needsReset = true;
				break;
			}
			case EventType::ChangeLightIntensity:
			{
				if (evt.lerp)
				{
					float current = renderer.lightManager.GetIntensity(evt.targetIndex);
					renderer.lightManager.SetIntensity(evt.targetIndex, current + (evt.floatValue - current) * t);
				}
				else
					renderer.lightManager.SetIntensity(evt.targetIndex, evt.floatValue);
				needsReset = true;
				break;
			}
			case EventType::ChangeLightDirection:
			{
				if (evt.lerp)
				{
					float3 current = renderer.lightManager.GetDirection(evt.targetIndex);
					renderer.lightManager.SetDirection(evt.targetIndex, lerp(current, evt.vec3Value, t));
				}
				else
					renderer.lightManager.SetDirection(evt.targetIndex, evt.vec3Value);
				needsReset = true;
				break;
			}
			case EventType::ChangeLightPosition:
			{
				if (evt.lerp)
				{
					float3 current = renderer.lightManager.GetPosition(evt.targetIndex);
					renderer.lightManager.SetPosition(evt.targetIndex, lerp(current, evt.vec3Value, t));
				}
				else
					renderer.lightManager.SetPosition(evt.targetIndex, evt.vec3Value);
				needsReset = true;
				break;
			}

			case EventType::ChangeMaterialColor:
			{
				if (evt.lerp)
				{
					float3 current = renderer.matManager.GetAlbedo(evt.targetIndex);
					renderer.matManager.SetAlbedo(evt.targetIndex, lerp(current, evt.vec3Value, t));
				}
				else
					renderer.matManager.SetAlbedo(evt.targetIndex, evt.vec3Value);
				needsReset = true;
				break;
			}
			case EventType::ChangeMaterialRoughness:
			{
				if (evt.lerp)
				{
					float current = renderer.matManager.GetRoughness(evt.targetIndex);
					renderer.matManager.SetRoughness(evt.targetIndex, current + (evt.floatValue - current) * t);
				}
				else
					renderer.matManager.SetRoughness(evt.targetIndex, evt.floatValue);
				needsReset = true;
				break;
			}
			case EventType::ChangeMaterialMetallic:
			{
				if (evt.lerp)
				{
					float current = renderer.matManager.GetMetallic(evt.targetIndex);
					renderer.matManager.SetMetallic(evt.targetIndex, current + (evt.floatValue - current) * t);
				}
				else
					renderer.matManager.SetMetallic(evt.targetIndex, evt.floatValue);
				needsReset = true;
				break;
			}
			case EventType::ChangeMaterialTransparency:
			{
				if (evt.lerp)
				{
					float current = renderer.matManager.GetTransparency(evt.targetIndex);
					renderer.matManager.SetTransparency(evt.targetIndex, current + (evt.floatValue - current) * t);
				}
				else
					renderer.matManager.SetTransparency(evt.targetIndex, evt.floatValue);
				needsReset = true;
				break;
			}

			//Sphere
			case EventType::ChangeSphereRadius:
			{
				if (evt.lerp)
				{
					Sphere current = renderer.primManager.GetSphere(evt.targetIndex);
					current.radius = (current.radius + (evt.floatValue - current.radius) * t);
					if (current.physicsIndex >= 0)
					{
						renderer.physicsManager.GetPhysicsObject(evt.targetIndex).radius = evt.floatValue;
					}
				}
				else
				{
					Sphere current = renderer.primManager.GetSphere(evt.targetIndex);
					current.radius = evt.floatValue;
					if (current.physicsIndex >= 0)
					{
						renderer.physicsManager.GetPhysicsObject(evt.targetIndex).radius = evt.floatValue;
					}
				}
				needsBVH = true;
				break;
			}
			case EventType::SphereOrbit:
			{
				SphereOrbit(
					renderer.primManager,
					currentTime, evt.StartTime, evt.StopTime,
					evt.targetIndex,          //first sphere index
					evt.splineIndex,		  //total sphere count
					evt.vec3Value,            //center
					evt.floatValue,           //minOrbitRadius
					1.4f,                     //maxOrbitRadius
					0.005f, 0.025f,           //sphere radius range
					evt.floatValue2,          //convergeTime in seconds
					evt.floatValue2);		  //disperse time
				needsBVH = true;
				break;
			}


			//Scene changes
			case EventType::BuildSceneCube:
				BuildSceneCube(renderer.scene, currentTime, evt.StartTime, evt.StopTime, renderer.lightManager, evt.targetIndex);
				needsReset = true;
				break;
			case EventType::BuildSceneCheckerboard:
				BuildSceneCheckerboard(renderer.scene, currentTime, evt.StartTime, evt.StopTime,
					(uint8_t)evt.targetIndex, (uint8_t)evt.splineIndex); //materials
				needsReset = true;
				break;
			case EventType::BuildSceneCircleHole:
				BuildSceneCircleHole(renderer.scene, currentTime, evt.StartTime, evt.StopTime, 
					evt.vec3Value.x,		//center x
					evt.vec3Value.y,		//center z
					evt.vec3Value.z,		//radius
					(int)evt.floatValue,	//roots count
					(int)evt.floatValue2,	//crack count
					(uint8_t)evt.targetIndex,	//root mat
					(uint8_t)evt.splineIndex);	//scene mat
				needsReset = true;
				break;
			case EventType::BuildSceneStatue:
				BuildSceneStatue(renderer.scene, currentTime, evt.StartTime, evt.StopTime, 
					(uint8_t)evt.targetIndex, (uint8_t)evt.splineIndex); //materials
				needsReset = true;
				break;
			case EventType::PulseSceneVoxels:
				PulseSceneVoxels(renderer.scene, currentTime, evt.StartTime, evt.StopTime, (int)evt.floatValue);
				needsReset = true;
				break;
			case EventType::PulseSceneGrow:
				PulseSceneGrow(renderer.scene, currentTime, evt.StartTime, evt.StopTime, (int)evt.floatValue, (uint8_t)evt.targetIndex);
				needsReset = true;
				break;
			case EventType::ChangeSceneMaterials:
				ChangeSceneMaterials(renderer.scene, currentTime, evt.StartTime, evt.StopTime, evt.targetIndex, evt.floatValue);
				needsReset = true;
				break;
			case EventType::BreakSceneFloor:
				BreakSceneFloor(renderer.scene, currentTime, evt.StartTime, evt.StopTime,
					evt.targetIndex, evt.splineIndex);
				needsReset = true;
				break;
			case EventType::SceneLightningStrikes:
			{
				SceneLightningStrikes(
					renderer.scene,
					currentTime, evt.StartTime, evt.StopTime,
					evt.splineIndex,		  // totalBolts
					evt.floatValue,           // boltDuration
					evt.floatValue2,          // boltGap
					(uint8_t)evt.targetIndex, // boltMat
					(int)evt.vec3Value.x,     // thickness
					(int)evt.vec3Value.y),    // branchCount
				needsReset = true;
				break;
			}
			

			//Special light effect
			case EventType::LightPulse:
			{
				LightPulse(
					renderer.lightManager, evt.targetIndex,
					currentTime, evt.StartTime, evt.StopTime,
					(int)evt.floatValue,        // pulseCount
					evt.vec3Value.x,            // minIntensity
					evt.vec3Value.y);           // maxIntensity
				needsReset = true;
				break;
			}
			case EventType::SpotlightAnglePulse:
			{
				SpotlightAnglePulse(
					renderer.lightManager, evt.targetIndex,
					currentTime, evt.StartTime, evt.StopTime,
					(int)evt.floatValue,    // pulseCount
					evt.vec3Value.x,        // minAngle
					evt.vec3Value.y);       // maxAngle
				needsReset = true;
				break;
			}
			case EventType::SpotlightCircle:
			{
				SpotlightCircle(
					renderer.lightManager, evt.targetIndex,
					currentTime, evt.StartTime, evt.StopTime,
					(int)evt.floatValue,    // loopCount
					evt.vec3Value,			// center
					evt.floatValue2);       // radius
				needsReset = true;
				break;
			}

			default: break;
			}
		}

		if (needsBVH) renderer.primManager.BuildBVH();
		if (needsReset || needsBVH) renderer.ResetAccumulator();
	}

	void EventManager::SortEvents()
	{
		std::sort(events, events + eventCount,
			[](const Event& a, const Event& b)
			{ return a.StartTime < b.StartTime; });
	}

}