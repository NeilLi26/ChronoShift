#include <iostream>
#include "ai_system.hpp"
#include "world_init.hpp"

void AISystem::step(float elapsed_ms)
{
	(void)elapsed_ms; // placeholder to silence unused warning until implemented

	bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;

	for (auto& ai : registry.aiStates.entities) {
		auto& aiComponent = registry.aiStates.get(ai);
		auto& currState = aiComponent.currState;

		auto& aiEntityPosition = registry.positions.get(ai);
		auto& aiEntityMovement = registry.movements.get(ai);
		auto& CollisionState = registry.collisionStates.get(ai);
		auto& player = registry.players.entities[0];
		auto& playerPosition = registry.positions.get(player).position;

		// if in future, put cart at last seen location
		if (CurrentlyInFuture) {
			if (!aiComponent.restoredFuture) {
				int playerTileY = (int)(playerPosition.y / GRID_CELL_HEIGHT_PX);
				int aiTileY = (int)(aiComponent.lastDetectedPos.y / GRID_CELL_HEIGHT_PX);
				// if player is still at same tile as last detected pos, then stop cart right before player
				if (playerPosition.x >= (aiComponent.lastDetectedPos.x - GRID_CELL_WIDTH_PX) && (playerPosition.x <= (aiComponent.lastDetectedPos.x + GRID_CELL_WIDTH_PX)
					&& playerTileY == aiTileY)) {
					aiEntityPosition.position.x = aiComponent.lastDetectedPos.x + -normalize(aiComponent.pastVelocity).x * GRID_CELL_WIDTH_PX;
				} 
				else {
					aiEntityPosition.position.x = aiComponent.lastDetectedPos.x;
				}

				// if ai entity wasn't moved in past, restore the future y value 
				// this is for when the ai entity has fallen in the future, to prevent ai entity from falling again
				if (abs(aiComponent.lastDetectedPos.x - aiComponent.futurePosition.x) < GRID_CELL_WIDTH_PX) {
					aiEntityPosition.position.y = aiComponent.futurePosition.y;
				} else {
					aiEntityPosition.position.y = aiComponent.lastDetectedPos.y;
				}
				aiComponent.restoredFuture = true;
			}
			aiComponent.futurePosition = aiEntityPosition.position;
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
			int aiTileY = (int)(aiEntityPosition.position.y / GRID_CELL_HEIGHT_PX);
			int playerTileY = (int)(playerPosition.y / GRID_CELL_HEIGHT_PX);
			// see if player is within range
			if (abs(aiEntityPosition.position.x - playerPosition.x) <= ((aiComponent.detectionRange + 0.5f) * GRID_CELL_WIDTH_PX)
				&& (aiTileY == playerTileY)) {
				aiComponent.lastDetectedPos.x = playerPosition.x;
				
				currState = AI_STATE_ID::MOVING_IN_RANGE;
			}
			

		} else if (currState == AI_STATE_ID::MOVING_IN_RANGE) {
			if (abs(aiEntityPosition.position.x - playerPosition.x) <= ((aiComponent.detectionRange + 0.5f) * GRID_CELL_WIDTH_PX)) {
				if (CollisionState.left || CollisionState.right)
				{
					continue;
				}
				aiComponent.lastDetectedPos.x = playerPosition.x;
				// move in direction of player
				aiEntityMovement.velocity.x = normalize(vec2(playerPosition.x - aiEntityPosition.position.x, 0)).x * AI_ENTITY_SPEED;
				if (abs(aiEntityPosition.position.x - playerPosition.x) < (GRID_CELL_WIDTH_PX / 2)) {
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

