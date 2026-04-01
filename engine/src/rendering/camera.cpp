#include "rendering/camera.h"
#include "template.h"

Camera::Camera() : 
	camPos(0),
	camTarget(0),
	topLeft(0),
	topRight(0),
	bottomLeft(0)
{
	// try to load a camera
	FILE* f;
	fopen_s(&f, "camera.bin", "rb");
	if (f)
	{
		fread(this, 1, sizeof(Camera), f);
		fclose(f);
	}
	else
	{
		// setup a basic view frustum
		camPos = float3(0, 0, -2);
		camTarget = float3(0, 0, -1);
		topLeft = float3(-aspect, 1, 0);
		topRight = float3(aspect, 1, 0);
		bottomLeft = float3(-aspect, -1, 0);
	}
}

Camera::~Camera()
{
	// save current camera
	FILE* f;
	fopen_s(&f, "camera.bin", "wb");
	if (f)
	{
		fwrite(this, 1, sizeof(Camera), f);
		fclose(f);
	}
}

Ray Camera::GetPrimaryRay(const float x, const float y)
{
	// calculate pixel position on virtual screen plane
	const float u = (float)x * (1.0f / SCRWIDTH);
	const float v = (float)y * (1.0f / SCRHEIGHT);

	const float3 P = topLeft + u * (topRight - topLeft) + v * (bottomLeft - topLeft);

	//Exit if depth of field is turned off
	if (!useDoF) return Ray(camPos, normalize(P - camPos));

	const float3 ahead = normalize(camTarget - camPos);
	const float3 right = normalize(cross(float3(0, 1, 0), ahead));
	const float3 up = normalize(cross(ahead, right));

	const float3 dir = P - camPos;

	if (apertureSize < 1e-6f) return Ray(camPos, dir);

	const float3 dirN = normalize(dir);
	const float t = focusDistance / dot(dirN, ahead);
	const float3 focalPoint = camPos + dirN * t;

	float ox, oy;
	do
	{
		ox = RandomFloat() * 2.0f - 1.0f;
		oy = RandomFloat() * 2.0f - 1.0f;
	} while (ox * ox + oy * oy > 1.0f);

	const float3 rayOrigin = camPos + right * (ox * apertureSize) + up * (oy * apertureSize);

	//New ray direction
	const float3 rayDir = normalize(focalPoint - rayOrigin);

	return Ray(rayOrigin, rayDir);
}

bool Camera::HandleInput(const float t)
{
	if (!WindowHasFocus()) return false;

	StorePreviousFrame();

	float speed = 1.5f * t;
	float3 ahead = normalize(camTarget - camPos);
	float3 tmpUp(0, 1, 0);
	float3 right = normalize(cross(tmpUp, ahead));
	float3 up = normalize(cross(ahead, right));

	bool changed = false;

	if (IsKeyDown(GLFW_KEY_UP)) camTarget -= speed * up, changed = true;
	if (IsKeyDown(GLFW_KEY_DOWN)) camTarget += speed * up, changed = true;
	if (IsKeyDown(GLFW_KEY_LEFT)) camTarget -= speed * right, changed = true;
	if (IsKeyDown(GLFW_KEY_RIGHT)) camTarget += speed * right, changed = true;

	ahead = normalize(camTarget - camPos);
	right = normalize(cross(tmpUp, ahead));
	up = normalize(cross(ahead, right));

	if (IsKeyDown(GLFW_KEY_A)) camPos -= speed * right, changed = true;
	if (IsKeyDown(GLFW_KEY_D)) camPos += speed * right, changed = true;
	if (IsKeyDown(GLFW_KEY_W)) camPos += speed * ahead, changed = true;
	if (IsKeyDown(GLFW_KEY_S)) camPos -= speed * ahead, changed = true;

	if (IsKeyDown(GLFW_KEY_R)) camPos += speed * up, changed = true;
	if (IsKeyDown(GLFW_KEY_F)) camPos -= speed * up, changed = true;

	camTarget = camPos + ahead;
	ahead = normalize(camTarget - camPos);
	up = normalize(cross(ahead, right));
	right = normalize(cross(up, ahead));

	topLeft = camPos + 2.0f * ahead - aspect * right + up;
	topRight = camPos + 2.0f * ahead + aspect * right + up;
	bottomLeft = camPos + 2.0f * ahead - aspect * right - up;

	hasMoved = changed;
	if (!changed) return false;
	return true;
}