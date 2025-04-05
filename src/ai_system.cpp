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

// find the first solid tile in the future that is underneath the ai
int findFirstSolidTile(vec2 aiPosition, Entity& currAiEntity) {
	int tileNum = NUM_GRIDS_VERTICAL;
	float yPos = NUM_GRIDS_VERTICAL * GRID_CELL_HEIGHT_PX;
	int aiTileX = (int)(aiPosition.x / GRID_CELL_WIDTH_PX);
	int aiTileY = (int)(aiPosition.y / GRID_CELL_HEIGHT_PX);
	for (auto& entity : registry.aabbColliders.entities) {
		auto& currPosition = registry.positions.get(entity).position;
		float currBlockRight = currPosition.x + GRID_CELL_WIDTH_PX / 2;
		float currBlockLeft = currPosition.x - GRID_CELL_WIDTH_PX / 2;

		float threshold = 3;
		float aiRightSide = aiPosition.x + GRID_CELL_WIDTH_PX / 2 - threshold;
		float aiLeftSide = aiPosition.x - GRID_CELL_WIDTH_PX / 2 + threshold;
		bool withinTileXRange = ((currBlockLeft <= aiLeftSide && aiLeftSide <= currBlockRight)
								|| (currBlockLeft <= aiRightSide && aiRightSide <= currBlockRight));
		int currTileY = (int)(currPosition.y / GRID_CELL_HEIGHT_PX);
		// search all tiles in the same column that are not the current ai or the player
		if (registry.FutureWorldElements.has(entity) && entity != currAiEntity && entity != registry.players.entities[0] && withinTileXRange) {
			if (currTileY > aiTileY && currTileY < tileNum) {
				tileNum = currTileY;
			}
		}
	}
	return tileNum;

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
		auto& aiPosScale = registry.positions.get(ai);
		auto& player = registry.players.entities[0];
		auto& playerPosition = registry.positions.get(player).position;
		auto& animation = registry.animations.get(ai);
		auto& cartRender = registry.CartRenderRequests.get(ai);

		if (aiEntityMovement.velocity.x != 0.0f)
		{
			float cartFlip = aiEntityMovement.velocity.x > 0.0f ? -1.0f : 1.0f;
			aiPosScale.scale.x = std::abs(aiPosScale.scale.x) * cartFlip;
		}
		else
		{
			animation.currFrame = 0;
		}
		
		cartRender.used_texture = (TEXTURE_ASSET_ID)((int)animation.baseAnimation + CurrentlyInFuture);
		// if in future, put cart at last seen location
		if (CurrentlyInFuture) {
			animation = fut;
			
			if (!aiComponent.restoredFuture) {
				int tileNum = findFirstSolidTile(aiEntityPosition.position, ai);
				aiEntityPosition.position.y = (tileNum - 0.5) * GRID_CELL_HEIGHT_PX;
				aiComponent.restoredFuture = true;
			}
			aiEntityMovement.velocity.x = 0;
			aiComponent.restoredPast = false;
			continue;
		}
		else
		{
			if (animation.totalFrames != pastAnimation.totalFrames)
			{
				animation = pastAnimation;
			}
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

