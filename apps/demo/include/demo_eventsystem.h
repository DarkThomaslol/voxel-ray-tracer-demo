#pragma once
#include "template.h"
#include "demo_renderer.h"
#include "scene/spline.h"
#include "audio/audio_player.h"

namespace Tmpl8::Demo
{
	static constexpr float DEMO_DURATION = 120.0f;

	enum class EventType : uint8_t
	{
		//Audio
		PlayAudioClip,

		//Skydomes
		LoadSkydome,

		//Camera
		ChangeCameraPosition,
		ChangeCameraViewDir,

		//Scenes
		EmptyScene,
		LoadScene,
		BuildSceneCube,
		BuildSceneBox,
		BuildSceneCircleHole,

		//Lights
		ChangeLightPosition,
		ChangeLightDirection,
		ChangeLightColor,
		ChangeLightIntensity,
		ChangeLightAngle,
		ChangeLightSoftBand,
		ToggleLight,

		LightPulse,
		SpotlightAnglePulse,
		SpotlightCircle,

		//Materials
		ChangeMaterialColor,
		ChangeMaterialF0,
		ChangeMaterialRoughness,
		ChangeMaterialAnisotropy,
		ChangeMaterialMetallic,
		ChangeMaterialTransparency,
		ChangeMaterialIOR,

		//Spheres
		AddSphere,
		RemoveSphere,
		ChangeSpheresMaterial,

		//Splines
		MoveCameraOnSpline,
		MoveLightOnSpline,
		MoveSphereOnSpline,

		//Newest ones so they don't mess up the existing events
		BuildSceneStatue,
		PulseSceneVoxels,
		PulseSceneGrow,
		ChangeSceneMaterials,
		BuildSceneCheckerboard,
		BreakSceneFloor,

		ChangeSphereRadius,
		AddSpherePhysics,
		TogglePhysics,

		SpawnSphereCloud,
		MoveSphereAmountOnSpline,
		DragonOnSpline,
		SphereOrbit,

		SceneLightningStrikes,

		COUNT //Always the lowest one for loops
	};

	struct Event
	{
		EventType type;
		float StartTime;
		float StopTime;
		bool lerp;
		bool fired = false;

		uint targetIndex;
		uint splineIndex;
		float floatValue;
		float floatValue2;
		float3 vec3Value;
		char stringValue[256];
	};

	class EventManager
	{
	public:
		static constexpr uint MAX_EVENTS = 8192;
		static constexpr uint MAX_SPLINES = 4096;

		EventManager();
		~EventManager() = default;

		//Splines
		void AddSpline(const SplinePath& path);
		void RemoveSpline(uint index);
		//Accessors for save system
		uint GetSplineCount() const { return splineCount; }
		const SplinePath* GetSplines() const { return splines; }
		void ClearSplines() { splineCount = 0; }

		//Events
		void AddEvent(const Event& e);
		void RemoveEvent(uint index);
		//Accessors for save system
		uint GetEventCount() const { return eventCount; }
		const Event* GetEvents() const { return events; }
		void LoadEvents(const Event* src, uint count);

		//Audio
		const AudioPlayer& GetAudioPlayer() const { return audioPlayer; }

		//Playback
		void Play() { playing = true; }
		void Pause() { playing = false; }
		void Reset();
		bool IsPlaying() const { return playing; }
		float GetTime() const { return currentTime; }
		void SetTime(float t) { currentTime = t; }

		void Tick(float deltaTime, DemoRenderer& renderer);

	private:
		float currentTime = 0.0f;
		bool playing = false;
		bool loop = false;

		uint splineCount = 0;
		SplinePath splines[MAX_SPLINES];

		uint eventCount = 0;
		Event events[MAX_EVENTS];

		AudioPlayer audioPlayer;

		void SortEvents();

		//Is event active over time range
		static bool IsRangeEvent(EventType type)
		{
			switch (type)
			{
			case EventType::MoveCameraOnSpline:
			case EventType::MoveLightOnSpline:
			case EventType::MoveSphereOnSpline:
			case EventType::MoveSphereAmountOnSpline:
			case EventType::DragonOnSpline:

			case EventType::ChangeLightColor:
			case EventType::ChangeLightIntensity:
			case EventType::ChangeLightDirection:
			case EventType::ChangeLightPosition:

			case EventType::ChangeMaterialColor:
			case EventType::ChangeMaterialRoughness:
			case EventType::ChangeMaterialMetallic:
			case EventType::ChangeMaterialTransparency:

			case EventType::ChangeSphereRadius:
			case EventType::SphereOrbit:

			case EventType::BuildSceneCube:
			case EventType::BuildSceneCircleHole:
			case EventType::BuildSceneCheckerboard:
			case EventType::BuildSceneStatue:
			case EventType::PulseSceneVoxels:
			case EventType::PulseSceneGrow:
			case EventType::ChangeSceneMaterials:
			case EventType::BreakSceneFloor:
			case EventType::SceneLightningStrikes:

			case EventType::LightPulse:
			case EventType::SpotlightAnglePulse:
			case EventType::SpotlightCircle:
				return true;
			default:
				return false;
			}
		}
	};
}