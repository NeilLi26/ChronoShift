// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include <iostream>

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const AABBCollider& motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return { abs(motion.scale.x), abs(motion.scale.y) };
}

// This is a SUPER APPROXIMATE check that puts a circle around the bounding boxes and sees
// if the center point of either object is inside the other's bounding-box-circle. You can
// surely implement a more accurate detection
bool collides(const AABBCollider& position1, const AABBCollider& position2)
{
	vec2 half_size1 = get_bounding_box(position1) / 2.0f;
	vec2 half_size2 = get_bounding_box(position2) / 2.0f;
	vec2 min1 = position1.position + position1.positionOffset - half_size1;
	vec2 max1 = position1.position + position1.positionOffset + half_size1;
	vec2 min2 = position2.position + position2.positionOffset - half_size2;
	vec2 max2 = position2.position + position2.positionOffset + half_size2;

	// horizontal overlap?
	if (max1.x < min2.x || min1.x > max2.x) return false;
	// vertical overlap?
	if (max1.y < min2.y || min1.y > max2.y) return false;
	return true;
}

// apply gravity to all entities that have a gravity component 
void handleGravity(float step_seconds) {
	for (auto& gravityEntity : registry.gravity.entities) {
		Gravity& gravityComponent = registry.gravity.get(gravityEntity);
		if (registry.positions.has(gravityEntity) && registry.movements.has(gravityEntity)) {
			Position& position = registry.positions.get(gravityEntity);
			Movement& movement = registry.movements.get(gravityEntity);
			// is the player in the air?
			if (registry.players.has(gravityEntity) && !registry.collisionStates.get(gravityEntity).bot && !(registry.collisionStates.get(gravityEntity).left && registry.collisionStates.get(gravityEntity).right)) 
			{
				movement.velocity.y += GRAVITY * step_seconds;
			}
		}
	}
}

void PhysicsSystem::step(float elapsed_ms)
{
	float step_seconds = elapsed_ms / 1000.f;
	// Move each entity that has motion (invaders, projectiles, and even towers [they have 0 for velocity])
	// based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto& position_registry = registry.positions;
	auto& movement_registry = registry.movements;
	auto& aabb_collision_registry = registry.aabbColliders;
	Position& PlayerPosition = position_registry.get(registry.players.entities[0]);

	for(uint i = 0; i< movement_registry.size(); i++)
	{
		Movement& movement = movement_registry.components[i];
		Entity entity = movement_registry.entities[i];
		Position& position = position_registry.get(entity);

		position.position += step_seconds * movement.velocity;

		if (aabb_collision_registry.has(entity))
		{
			aabb_collision_registry.get(entity).position = position.position;
		}
	}

	// check for collisions between all moving entities
	for(uint i = 0; i < movement_registry.components.size(); i++)
	{
		Entity entity_i = movement_registry.entities[i];
		AABBCollider& position_i = aabb_collision_registry.get(entity_i);
		
		// note starting j at i+1 to compare all (i,j) pairs only once (and to not compare with itself)
		for(uint j = 0; j < aabb_collision_registry.components.size(); j++)
		{
			AABBCollider& position_j = aabb_collision_registry.components[j];
			if (position_j.position == position_i.position && position_j.positionOffset == position_i.positionOffset)
				continue;
				
			if (collides(position_i, position_j))
			{
				Entity entity_j = aabb_collision_registry.entities[j];
				if (!registry.players.has(entity_j))
				{
					registry.collisions.emplace_with_duplicates(entity_j, entity_i);
				}
				// Create a collisions event
				// We are abusing the ECS system a bit in that we potentially insert muliple collisions for the same entity
				// CK: why the duplication, except to allow searching by entity_id
				//registry.collisions.emplace_with_duplicates(entity_i, entity_j);
				
			}
		}
	}

	handleGravity(step_seconds);

	// Ensure player stays within window
	Entity& PlayerEntity = registry.players.entities[0];
	Position& playerPosition = registry.positions.get(PlayerEntity);
	// player has reached the floor, reset jump
	if (playerPosition.position.y > (WINDOW_HEIGHT_PX - Player_BB_HEIGHT / 2)) {
		registry.players.get(PlayerEntity).isOnGround = true;
		Movement& playerMovements = registry.movements.get(PlayerEntity);
	}
}