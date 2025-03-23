#include <iostream>
#include "world_init.hpp"
#include "readable_system.hpp"

void ReadableSystem::step()
{
	auto& readables = registry.readables;
	Entity& playerEntity = registry.players.entities[0];
	Position& PlayerPosition = registry.positions.get(playerEntity);
	bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;
	AABBCollider& collider = registry.aabbColliders.get(playerEntity);
	vec2& calculatedPosition = PlayerPosition.position + collider.positionOffset;

	for (int i = 0; i < readables.size(); i++)
	{
		Readable& readable = readables.components[i];
		readable.bPlayerOn = false;

		float dx = calculatedPosition.x - readable.pos.x;
		float dy = calculatedPosition.y - readable.pos.y;
		if (!CurrentlyInFuture && dx * dx + dy * dy <= readable.radius * readable.radius * GRID_CELL_WIDTH_PX * GRID_CELL_WIDTH_PX)
		{
			readable.bPlayerOn = true;
		}
	}
}