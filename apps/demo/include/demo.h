#pragma once
#include "demo_renderer.h"
#include "demo_eventsystem.h"
#include "demo_editor.h"

namespace Tmpl8::Demo
{
	class DemoProject : public Application
	{
	public:
		DemoProject();
		~DemoProject() = default;

		void Init() override;
		void Tick(float deltaTime) override;
		void UI() override;

		void Shutdown() override;

	private:
		DemoRenderer renderer;
		EventManager eventManager;
		DemoEditor editor;
		bool showEditor;
	};
}