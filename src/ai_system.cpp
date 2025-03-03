#include <iostream>
#include "ai_system.hpp"
#include "world_init.hpp"

void AISystem::step(float elapsed_ms)
{
	(void)elapsed_ms; // placeholder to silence unused warning until implemented

	for (auto& ai : registry.aiStates.entities) {
		auto& aiComponent = registry.aiStates.get(ai);
		auto& currState = aiComponent.currState;

		auto& aiEntityPosition = registry.positions.get(ai);
		auto& aiEntityMovement = registry.movements.get(ai);

		auto& player = registry.players.entities[0];
		auto& playerPosition = registry.positions.get(player).position;
		std::cout << "last detected x: " << aiComponent.lastDetectedPosX << std::endl;
		std::cout << "player pos x: " << playerPosition.x << std::endl;
		if (currState == AI_STATE_ID::IDLE) {
			std::cout << "idle" << std::endl;
			// see if player is within range
			if (abs(aiEntityPosition.position.x - playerPosition.x) <= ((aiComponent.detectionRange + 0.5f) * GRID_CELL_WIDTH_PX)) {
				aiComponent.lastDetectedPosX = playerPosition.x;
				
				currState = AI_STATE_ID::MOVING_IN_RANGE;
			}
			

		} else if (currState == AI_STATE_ID::MOVING_IN_RANGE) {
			if (abs(aiEntityPosition.position.x - playerPosition.x) <= ((aiComponent.detectionRange + 0.5f) * GRID_CELL_WIDTH_PX)) {
				//aiComponent.lastDetectedPosX = playerPosition.x;

				//std::cout << "moving :D" << std::endl;
				/*std::cout << "moving in range: " << abs(aiEntityPosition.position.x - aiComponent.lastDetectedPosX) << std::endl;*/
				aiEntityMovement.velocity.x = normalize(vec2(playerPosition.x - aiEntityPosition.position.x, 0)).x * AI_ENTITY_SPEED;
				if (abs(aiEntityPosition.position.x - playerPosition.x) <= 3) {
					aiEntityMovement.velocity.x = 0;
					currState = AI_STATE_ID::IDLE;
				}
			} 
			else {
				aiComponent.lastDetectedPosX = playerPosition.x;
				currState = AI_STATE_ID::MOVING_OUT_OF_RANGE;
			}
			
			//if (aiEntityPosition.position.x <= aiComponent.lastDetectedPosX) {
			//	// need to move right
			//	int dir = 1;
			//	aiEntityMovement.velocity = dir * 
			//	std::cout << " to the left??" << std::endl;
			//}
			//else {
			//	// need to move left
			//	std::cout << "to the right?? " << std::endl;
			//}
		} else if (currState == AI_STATE_ID::MOVING_OUT_OF_RANGE) {
			std::cout << "moving out of range" << std::endl;
			aiEntityMovement.velocity.x = normalize(vec2(aiComponent.lastDetectedPosX - aiEntityPosition.position.x, 0)).x * AI_ENTITY_SPEED;
			if (abs(aiEntityPosition.position.x - aiComponent.lastDetectedPosX) <= 3) {
				aiEntityMovement.velocity.x = 0;
				currState = AI_STATE_ID::IDLE;
			}
		}
	}
}