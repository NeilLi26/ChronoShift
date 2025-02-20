// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include <iostream>

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const Position& motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return { abs(motion.scale.x), abs(motion.scale.y) };
}

// This is a SUPER APPROXIMATE check that puts a circle around the bounding boxes and sees
// if the center point of either object is inside the other's bounding-box-circle. You can
// surely implement a more accurate detection
bool collides(const Position& position1, const Position& position2)
{
	//vec2 dp = position1.position - position2.position;
	//float dist_squared = dot(dp,dp);
	//const vec2 other_bonding_box = get_bounding_box(position1) / 2.f;
	//const float other_r_squared = dot(other_bonding_box, other_bonding_box);
	//const vec2 my_bonding_box = get_bounding_box(position2) / 2.f;
	//const float my_r_squared = dot(my_bonding_box, my_bonding_box);
	//const float r_squared = max(other_r_squared, my_r_squared);
	//if (dist_squared < r_squared)
	//	return true;
	//return false;

	// vertical horizontal overlap
	vec2 half_size1 = get_bounding_box(position1) / 2.0f;
	vec2 half_size2 = get_bounding_box(position2) / 2.0f;
	vec2 min1 = position1.position - half_size1;
	vec2 max1 = position1.position + half_size1;
	vec2 min2 = position2.position - half_size2;
	vec2 max2 = position2.position + half_size2;

	if (max1.x < min2.x || min1.x > max2.x) return false;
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
			if (registry.players.has(gravityEntity) && !registry.collisionStates.get(gravityEntity).bot) {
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

	for(uint i = 0; i< movement_registry.size(); i++)
	{
		Movement& movement = movement_registry.components[i];
		Entity entity = movement_registry.entities[i];
		Position& position = position_registry.get(entity);

		position.position += step_seconds * movement.velocity;
	}

	// check for collisions between all moving entities
	for(uint i = 0; i < movement_registry.components.size(); i++)
	{
		Entity entity_i = movement_registry.entities[i];
		Position& position_i  = position_registry.get(entity_i);
		
		// note starting j at i+1 to compare all (i,j) pairs only once (and to not compare with itself)
		for(uint j = i+1; j < position_registry.components.size(); j++)
		{
			Position& position_j = position_registry.components[j];
			if (collides(position_i, position_j))
			{
				Entity entity_j = position_registry.entities[j];
				// Create a collisions event
				// We are abusing the ECS system a bit in that we potentially insert muliple collisions for the same entity
				// CK: why the duplication, except to allow searching by entity_id
				registry.collisions.emplace_with_duplicates(entity_i, entity_j);
				registry.collisions.emplace_with_duplicates(entity_j, entity_i);
			}
		}
	}

	handleGravity(step_seconds);

	// Ensure player stays within window
	Entity& PlayerEntity = registry.players.entities[0];
	Position& playerPosition = registry.positions.get(PlayerEntity);
	if (playerPosition.position.x < (Player_BB_WIDTH / 2)) {
		playerPosition.position.x = Player_BB_WIDTH / 2;
	}
	if (playerPosition.position.x > WINDOW_WIDTH_PX - Player_BB_WIDTH / 2) {
		playerPosition.position.x = WINDOW_WIDTH_PX - Player_BB_WIDTH / 2;
	}
	if (playerPosition.position.y < Player_BB_HEIGHT / 2) {
		playerPosition.position.y = Player_BB_HEIGHT / 2;
	}
	// TODO M1: player has reached the floor, reset jump
	// TODO M1: will need to reset jump based on collisions instead of this
	if (playerPosition.position.y > (WINDOW_HEIGHT_PX - Player_BB_HEIGHT / 2)) {
		playerPosition.position.y = (WINDOW_HEIGHT_PX - Player_BB_HEIGHT / 2);
		registry.players.get(PlayerEntity).isOnGround = true;
		Movement& playerMovements = registry.movements.get(PlayerEntity);
		playerMovements.velocity.y = 0.0f;
	}
}