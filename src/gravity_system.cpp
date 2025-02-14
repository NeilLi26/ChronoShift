// internal
#include "gravity_system.hpp"
#include "world_init.hpp"
#include <iostream>

// M1: Basic Physics
void GravitySystem::step(float elapsed_ms)
{
	// apply gravity to all entities that have a gravity component 
	for (auto& gravityEntity : registry.gravity.entities) {
		Gravity& gravityComponent = registry.gravity.get(gravityEntity);
		if (registry.positions.has(gravityEntity) && registry.movements.has(gravityEntity)) {
			Position& position = registry.positions.get(gravityEntity);
			Movement& movement = registry.movements.get(gravityEntity);
			movement.velocity.y += GRAVITY * elapsed_ms;
			position.position.y += movement.velocity.y * elapsed_ms;
		}
	}
}