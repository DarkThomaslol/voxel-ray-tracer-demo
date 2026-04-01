#pragma once
#include "core/ray.h"
#include "tmpl8math.h"
#include "common.h"

namespace Tmpl8 {

	class Camera
	{
	public:
		Camera();
		~Camera();

		Ray GetPrimaryRay(const float x, const float y);
		bool HandleInput(const float t);

		float aspect = (float)SCRWIDTH / (float)SCRHEIGHT;
		float3 camPos, camTarget;
		float3 topLeft, topRight, bottomLeft;

		bool useDoF = false;
		float apertureSize = 0.05f;
		float focusDistance = 2.0f;

		float3 prevCamPos, prevTopLeft, prevTopRight, prevBottomLeft;
		bool hasMoved = false;

		void StorePreviousFrame()
		{
			prevCamPos = camPos;
			prevTopLeft = topLeft;
			prevTopRight = topRight;
			prevBottomLeft = bottomLeft;
		}
	};

}
