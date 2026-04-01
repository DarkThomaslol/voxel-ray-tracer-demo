#pragma once
#include "template.h"
#include "scene/scene.h"

namespace Tmpl8
{
	struct RigidBody
	{
		float3 position;
		float3 velocity;
		float mass;
	};

	struct PhysicsObject
	{
		RigidBody body;
		float radius; //Just spheres only
		bool isGrounded;
	};

	class PhysicsManager
	{
	public:
		static constexpr uint MAX_OBJECTS = 256;
		const float3 GRAVITY = {0.f, -9.81f, 0.f};
		static constexpr float SLEEP_THRESHOLD = 0.01f;
		static constexpr float DAMPING = 0.5f;
		static constexpr float RESTITUTION = 0.5f;

		PhysicsManager();
		~PhysicsManager() = default;

		bool Update(const Scene& scene, float dt);

		void AddPhysicsObject(const PhysicsObject& object);
		void RemovePhysicsObject(uint index);
		PhysicsObject& GetPhysicsObject(uint index) { return objects[index]; }

		uint GetPhysicsObjectCount() const { return objectCount; }
		void Clear() { objectCount = 0; }

	private:
		PhysicsObject objects[MAX_OBJECTS];
		uint objectCount;

		//Update position
		void Integrate(PhysicsObject& object, float dt);
		void ApplyGravity(PhysicsObject& object, float dt);

		//Sleep check
		bool IsMoving(PhysicsObject& object, const Scene& scene);

		void ResolveCollision(PhysicsObject& object, const float3& normal);
	};
}