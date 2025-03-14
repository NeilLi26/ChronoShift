#include <iostream>
#include "ai_system.hpp"
#include "world_init.hpp"


// checks if player is in detection range of the ai
bool isInRange(Entity& aiEntity, vec2& playerPosition, AiState& aiComponent) {
	Position& aiEntityPosition = registry.positions.get(aiEntity);
	Player& playerComponent = registry.players.get(registry.players.entities[0]);
	int aiTileY = (int)(aiEntityPosition.position.y / GRID_CELL_HEIGHT_PX);
	int playerTileY = (int)((playerPosition.y + Player_BB_HEIGHT / 2) / GRID_CELL_HEIGHT_PX);

	int aiTileX = (int)(aiEntityPosition.position.x / GRID_CELL_WIDTH_PX);
	int playerTileX = (int)(playerPosition.x / GRID_CELL_WIDTH_PX);

	bool blockedByWall = false;

	for (auto& entity : registry.aabbColliders.entities) {
		// search non-ai and non-player tiles
		if (entity != aiEntity && entity != registry.players.entities[0] && registry.PastWorldElements.has(entity)) {
			auto& component = registry.aabbColliders.get(entity);
			// check if there's a tile between the player and the ai entity
			if (registry.positions.has(entity)) {
				int tileX = (int)(registry.positions.get(entity).position.x / GRID_CELL_WIDTH_PX);
				int tileY = (int)(registry.positions.get(entity).position.y / GRID_CELL_WIDTH_PX);
				if ((aiTileY == tileY) 
					&& (playerTileY == tileY) 
					&& ((tileX == playerTileX) || ((playerTileX <= tileX) && (tileX < aiTileX)))) {
					blockedByWall = true;
					break;
				}
			}
		}
	} 
	return (!blockedByWall
			&& !registry.GlobalWorldCheck.components[0].InFuture
			&& !playerComponent.stuckInWall
			&& (abs(aiEntityPosition.position.x - playerPosition.x) <= ((aiComponent.detectionRange + 0.5f) * GRID_CELL_WIDTH_PX))
			&& (aiTileY == playerTileY));
}

void AISystem::step(float elapsed_ms)
{
	(void)elapsed_ms; // placeholder to silence unused warning until implemented

	bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;

	for (auto& ai : registry.aiStates.entities) {
		auto& aiComponent = registry.aiStates.get(ai);
		auto& currState = aiComponent.currState;

		auto& aiEntityPosition = registry.positions.get(ai);
		auto& aiEntityMovement = registry.movements.get(ai);
		auto& player = registry.players.entities[0];
		auto& playerPosition = registry.positions.get(player).position;

		// if in future, put cart at last seen location
		if (CurrentlyInFuture) {
			if (!aiComponent.restoredFuture) {
				// if ai entity wasn't moved in past, restore the future y value 
				// when ai entity has fallen in future, it shouldn't fall again if it hadn't moved in the past
				if (aiComponent.pastPosition.x == aiComponent.futurePosition.x) {
					aiEntityPosition.position.y = aiComponent.futurePosition.y;
				} else {
					aiEntityPosition.position.y = aiComponent.pastPosition.y;
				}
				aiComponent.restoredFuture = true;
				aiComponent.futurePosition.x = aiComponent.pastPosition.x;
			}
			aiComponent.futurePosition.y = aiEntityPosition.position.y;
			aiEntityMovement.velocity.x = 0;
			aiComponent.restoredPast = false;
			continue;
		}

		if (!aiComponent.restoredPast) {
			// restore past position and velocity values 
			aiEntityPosition.position = aiComponent.pastPosition;
			aiEntityMovement.velocity = aiComponent.pastVelocity;
			aiComponent.restoredPast = true;
			aiComponent.restoredFuture = false;
		}

		if (currState == AI_STATE_ID::IDLE) {
			if (isInRange(ai, playerPosition, aiComponent)) {
				aiComponent.lastDetectedPos.x = playerPosition.x;
				currState = AI_STATE_ID::MOVING_IN_RANGE;
			}
			

		} else if (currState == AI_STATE_ID::MOVING_IN_RANGE) {
			if (isInRange(ai, playerPosition, aiComponent)) {
				aiComponent.lastDetectedPos.x = playerPosition.x;
				// move in direction of player
				aiEntityMovement.velocity.x = normalize(vec2(playerPosition.x - aiEntityPosition.position.x, 0)).x * AI_ENTITY_SPEED;
				if (abs(aiEntityPosition.position.x - playerPosition.x) <= GRID_CELL_WIDTH_PX) {
					aiEntityMovement.velocity.x = 0;
					currState = AI_STATE_ID::IDLE;
				}
			} 
			else {
				aiComponent.lastDetectedPos.x = playerPosition.x;
				currState = AI_STATE_ID::MOVING_OUT_OF_RANGE;
			}
			// keep track of past position and velocity
			aiComponent.pastPosition = aiEntityPosition.position;
			aiComponent.pastVelocity = aiEntityMovement.velocity;
		} else if (currState == AI_STATE_ID::MOVING_OUT_OF_RANGE) {
			aiEntityMovement.velocity.x = normalize(vec2(aiComponent.lastDetectedPos.x - aiEntityPosition.position.x, 0)).x * AI_ENTITY_SPEED;
			
			if (isInRange(ai, playerPosition, aiComponent)) {
				currState = AI_STATE_ID::MOVING_IN_RANGE;
			}

			if (abs(aiEntityPosition.position.x - aiComponent.lastDetectedPos.x) < (GRID_CELL_WIDTH_PX / 2)) {
				aiEntityMovement.velocity.x = 0;
				currState = AI_STATE_ID::IDLE;
			}
			// keep track of past position and velocity
			aiComponent.pastPosition = aiEntityPosition.position;
			aiComponent.pastVelocity = aiEntityMovement.velocity;
		}
	}
}

