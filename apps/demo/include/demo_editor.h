#pragma once
#include "template.h"
#include "demo_renderer.h"
#include "demo_eventsystem.h"
#include "demo_saving.h"
#include "scene/spline.h"

/* THIS EDITOR IS MADE BY AI */

namespace Tmpl8::Demo
{
	class DemoEditor
	{
	public:
		DemoEditor() = default;
		~DemoEditor() = default;

		bool Draw(DemoRenderer& renderer, EventManager& eventMgr);

	private:
		// Sub-panels
		bool DrawDebugInfo(DemoRenderer& renderer, EventManager& eventMgr);
		bool DrawCamera(DemoRenderer& renderer);
		bool DrawSkydome(DemoRenderer& renderer);
		bool DrawLights(DemoRenderer& renderer);
		bool DrawMaterials(DemoRenderer& renderer);
		bool DrawSpheres(DemoRenderer& renderer);
		bool DrawSplines(DemoRenderer& renderer, EventManager& eventMgr);
		bool DrawEvents(EventManager& eventMgr);
		bool DrawTimeline(EventManager& eventMgr);
		bool DrawSaveLoad(DemoRenderer& renderer, EventManager& eventMgr);

		// Panel visibility
		bool showDebugInfo = true;
		bool showCamera = false;
		bool showSkydome = false;
		bool showLights = false;
		bool showMaterials = false;
		bool showSpheres = false;
		bool showSplines = false;
		bool showEvents = false;
		bool showTimeline = true;
		bool showSaveLoad = true;

		// Selection state
		int selectedLight = -1;
		int selectedSphere = -1;
		int selectedSpline = -1;
		int selectedSplinePoint = -1;
		int selectedEvent = -1;

		// Helpers
		static const char* EventTypeName(EventType type);
	};
}
