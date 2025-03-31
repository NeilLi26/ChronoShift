// internal
#include "moving_platform_system.hpp"
#include "world_init.hpp"
#include <iostream>

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_collider_bounding_box(const AABBCollider& motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return { abs(motion.scale.x), abs(motion.scale.y) };
}

// This is a SUPER APPROXIMATE check that puts a circle around the bounding boxes and sees
// if the center point of either object is inside the other's bounding-box-circle. You can
// surely implement a more accurate detection
bool PlayerOnPlatform(const AABBCollider& PlayerPosition, const AABBCollider& MovingPlatforCollider)
{
	vec2 half_size1 = get_collider_bounding_box(PlayerPosition) / 2.0f;
	vec2 half_size2 = get_collider_bounding_box(MovingPlatforCollider) / 2.0f;
	vec2 min1 = PlayerPosition.position + PlayerPosition.positionOffset - half_size1;
	vec2 max1 = PlayerPosition.position + PlayerPosition.positionOffset + half_size1;
	vec2 min2 = MovingPlatforCollider.position + MovingPlatforCollider.positionOffset - vec2(0, GRID_CELL_HEIGHT_PX * 0.1f) - half_size2;
	vec2 max2 = MovingPlatforCollider.position + MovingPlatforCollider.positionOffset - vec2(0, GRID_CELL_HEIGHT_PX * 0.1f) + half_size2;

	// horizontal overlap?
	if (max1.x < min2.x || min1.x > max2.x) return false;
	// vertical overlap?
	if (max1.y < min2.y || min1.y > max2.y) return false;
	// player under plaftorm
	if (min1.y > min2.y) return false;
	return true;
}

void MovingPlatformSystem::step(float elapsed_ms)
{
	float step_seconds = elapsed_ms / 1000.f;
	// Move each entity that has motion (invaders, projectiles, and even towers [they have 0 for velocity])
	// based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto& position_registry = registry.positions;
	auto& movement_registry = registry.movements;
	auto& aabb_collision_registry = registry.aabbColliders;
	auto& moving_platforms_registry = registry.movingPlatforms;

	// update accumulated time
	platform_timer += elapsed_ms / 1000.f;
	// using sin wave for smooth back and forth
	float t = 0.5f * (1.0f + sin(platform_timer * M_PI / PLATFORM_CYCLE_TIME_SECONDS));
	AABBCollider& PlayerCollider = registry.aabbColliders.get(registry.players.entities[0]);
	Position& PlayerPosition = registry.positions.get(registry.players.entities[0]);
	vec2& calculatedPosition = PlayerPosition.position + PlayerCollider.positionOffset;
	Player& Player = registry.players.get(registry.players.entities[0]);

	for (uint i = 0; i < registry.movingPlatforms.size(); i++) {
		Entity& tile_entity = registry.movingPlatforms.entities[i];
		Position& tile_position = position_registry.get(tile_entity);
		Tile& tile = registry.tiles.get(tile_entity);
		AABBCollider& collider = registry.aabbColliders.get(tile_entity);
		// use mix interpolation for smooth back and forth movement
		vec2 newPos = mix(tile.startPos, tile.endPos, t);

		if (!Player.stuckInWall && PlayerOnPlatform(PlayerCollider, collider) && !registry.GlobalWorldCheck.components[0].InFuture && collider.position.y - calculatedPosition.y > 0.4f * (collider.scale.x + PlayerCollider.scale.y))
		{
			vec2 playerMovement = vec2(newPos.x - tile_position.position.x, std::max(0.0f, newPos.y - tile_position.position.y));
			PlayerPosition.position += playerMovement;
		}

		tile_position.position = vec2(newPos.x, newPos.y);
		collider.position = tile_position.position;
	}

}