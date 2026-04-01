#pragma once
#include "camera.h"
#include "ray.h"
#include "scene.h"
#include "template.h"
#include "app.h"

namespace Tmpl8::Materialization
{
	class MaterialRenderer : public Application
	{
	public:
		MaterialRenderer() = default;
		~MaterialRenderer() = default;

		void Init() override;

		float3 Trace(Ray& ray, int, int, int);
		float3 TraceTransparent(const float3& N, const float3& I, const float3& dir, float ior, int depth);

		void Tick(float deltaTime) override;
		void UI() override;

		void Shutdown() override;

		void MouseUp(int button) { button = 0; }
		void MouseDown(int button) { button = 0; }
		void MouseMove(int x, int y) { mousePos.x = x, mousePos.y = y; }
		void MouseWheel(float y) { y = 0; }
		void KeyUp(int key) { key = 0; }
		void KeyDown(int key) { key = 0; }

		void ResetAccumulator();

	private:
		int2 mousePos;
		float3* accumulator;
		float3* history;
		Scene scene;
		Camera camera;
	};
}