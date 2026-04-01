#include "demo.h"
#include "demo_saving.h"

namespace Tmpl8::Demo
{
	DemoProject::DemoProject() : showEditor(false)
	{
	}

	void DemoProject::Init()
	{
		renderer.Init();

		DemoState* s = new DemoState();
		if (LoadDemoState("assets/saves/demo.bin", *s))
		{
			ApplyState(*s, renderer, eventManager);
		}
		delete s;

		eventManager.Play();
	}

	void DemoProject::Tick(float deltaTime)
	{
		renderer.Tick(deltaTime, screen);
		eventManager.Tick(deltaTime, renderer);
	}

	void DemoProject::UI()
	{
		ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Once);
		ImGui::SetNextWindowSize(ImVec2(120, 0), ImGuiCond_Once);
		if (ImGui::Begin("##EditorToggle", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize))
		{
			ImGui::Checkbox("Editor", &showEditor);
		}
		ImGui::End();

		if (showEditor)
		{
			if (editor.Draw(renderer, eventManager))
				renderer.ResetAccumulator();
		}
	}

	void DemoProject::Shutdown()
	{
		renderer.Shutdown();
	}
}