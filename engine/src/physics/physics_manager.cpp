#include "physics/physics_manager.h"
#include "physics/collision_detection.h"

namespace Tmpl8
{
	PhysicsManager::PhysicsManager() :
		objects(),
		objectCount(0)
	{
	}

	void PhysicsManager::AddPhysicsObject(const PhysicsObject& object)
	{
		if (objectCount >= MAX_OBJECTS) return;
		objects[objectCount++] = object;
	}

	void PhysicsManager::RemovePhysicsObject(uint index)
	{
		if (index >= objectCount) return;
		for (uint i = index; i < objectCount - 1; i++)
			objects[i] = objects[i + 1];
		objectCount--;
	}

	bool PhysicsManager::Update(const Scene& scene, float dt)
	{
		if (objectCount == 0) return false;

		bool hasMovement = false;

		//Substeps prevent tunneling through thin surfaces
		const int substeps = 4;
		const float subDt = dt / (float)substeps;

		for (uint i = 0; i < objectCount; i++)
		{
			if (!IsMoving(objects[i], scene)) continue;

			objects[i].isGrounded = false;

			for (int step = 0; step < substeps; step++)
			{
				ApplyGravity(objects[i], subDt);
				Integrate(objects[i], subDt);

				float3 N;
				float depth;
				if (SphereCast(scene, objects[i].body.position, objects[i].radius, objects[i].body.velocity, N, depth))
				{
					objects[i].body.position += N * (depth + 0.001f); //push out + small margin
					ResolveCollision(objects[i], N);
				}
			}

			hasMovement = true;
		}

		return hasMovement;
	}

	void PhysicsManager::Integrate(PhysicsObject& object, float dt)
	{
		object.body.position += object.body.velocity * dt;
		object.body.velocity *= powf(DAMPING, dt);
	}

	void PhysicsManager::ApplyGravity(PhysicsObject& object, float dt)
	{
		object.body.velocity += GRAVITY * dt;
	}

	bool PhysicsManager::IsMoving(PhysicsObject& object, const Scene& scene)
	{
		if (!object.isGrounded) return true;
		if (length(object.body.velocity) > SLEEP_THRESHOLD) return true;

		//Check if ground still exists
		float3 N;
		float depth;
		if (!SphereCast(scene, object.body.position, object.radius, object.body.velocity, N, depth))
		{
			object.isGrounded = false;
			return true;
		}

		return false;
	}

	void PhysicsManager::ResolveCollision(PhysicsObject& object, const float3& normal)
	{
		float vn = dot(object.body.velocity, normal);
		float3 normalComponent = normal * vn;
		float3 tangentComponent = object.body.velocity - normalComponent;

		float3 reflected = -normalComponent * RESTITUTION;

		//If the bounce is tiny kill it so the ball settles
		if (length(reflected) < SLEEP_THRESHOLD)
		{
			object.body.velocity = tangentComponent;
		}
		else
		{
			object.body.velocity = tangentComponent + reflected;
		}

		if (normal.y > 0.7f) object.isGrounded = true;
	}
}