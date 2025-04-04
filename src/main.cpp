
#define GL3W_IMPLEMENTATION
#include <gl3w.h>

// stdlib
#include <chrono>
#include <iostream>

// internal
#include "ai_system.hpp"
#include "physics_system.hpp"
#include "render_system.hpp"
#include "world_system.hpp"
#include "particle_system.hpp"
#include "moving_platform_system.hpp"
#include "readable_system.hpp"
#include "light_system.hpp"

using Clock = std::chrono::high_resolution_clock;

bool bCracking = false;
float bCrackingTime = 0.0f;
int prevShiftAmount = 0;

// Entry point
int main()
{
	// global systems
	AISystem	   ai_system;
	WorldSystem    world_system;
	RenderSystem   renderer_system;
	PhysicsSystem  physics_system;
	ParticleSystem particle_system;
	MovingPlatformSystem moving_platform_system;
	ReadableSystem readable_system;
	LightSystem light_system;

	// initialize window
	GLFWwindow* window = world_system.create_window();
	if (!window) {
		// Time to read the error message
		std::cerr << "ERROR: Failed to create window.  Press any key to exit" << std::endl;
		getchar();
		return EXIT_FAILURE;
	}

	// initialize the main systems
	renderer_system.init(window);
	world_system.init(&renderer_system);
	particle_system.init(&renderer_system);
	light_system.init(&renderer_system);

	// variable timestep loop
	auto t = Clock::now();
	while (!world_system.is_over()) {
		
		// processes system messages, if this wasn't present the window would become unresponsive
		glfwPollEvents();

		// calculate elapsed times in milliseconds from the previous iteration
		auto now = Clock::now();
		float elapsed_ms = std::min((float)(std::chrono::duration_cast<std::chrono::microseconds>(now - t)).count() / 1000, 100.0f);
		t = now;
		GAME_SCREEN_ID game_screen = world_system.get_game_screen();

		if (game_screen != GAME_SCREEN_ID::LEVEL_SELECTOR && game_screen != GAME_SCREEN_ID::MAIN_MENU && game_screen != GAME_SCREEN_ID::PAUSE_MENU) {
			// CK: be mindful of the order of your systems and rearrange this list only if necessary
			moving_platform_system.step(elapsed_ms);

			// end animation
			if (world_system.bEndingAnimation && !world_system.GetLevelComplete())
			{
				Entity& PlayerEntity = registry.players.entities[0];
				Player& p = registry.players.components[0];
				Position& pos = registry.positions.get(PlayerEntity);
				Movement& m = registry.movements.get(PlayerEntity);

				if (pos.position.x < GRID_CELL_WIDTH_PX * 7.5f)
				{
					m.velocity.x = PLAYER_MAX_SPEED * 0.4f;
				}
				else
				{
					m.velocity.x = 0.0f;
					pos.position.x = GRID_CELL_WIDTH_PX * 7.5f;
					if (p.isOnGround == true)
					{
						world_system.forceJump(p, m);
					}
					else if (m.velocity.y >= 0.0f)
					{
						m.velocity.y = 0.0f;
						bCracking = true;
					}
				}
			}
			if (bCracking)
			{
				ScreenState& screen = registry.screenStates.components[0];
				bCrackingTime += elapsed_ms;

				int CurrScale = std::min(5, (int) (bCrackingTime / 1200.0f));
				screen.shiftamount = CurrScale * 0.5f;

				if (prevShiftAmount < CurrScale)
				{
					world_system.PlayShiftingSoundEffect();
				}

				prevShiftAmount = CurrScale;

				if (bCrackingTime > 8500.0f && bCrackingTime < 12000.0f)
				{
					if (renderer_system.bCrackedGlass == false)
					{
						world_system.PlayStuckSoundEffect();
					}
					renderer_system.bCrackedGlass = true;
				}
				if (bCrackingTime > 12000.0f)
				{
					world_system.PlayShiftingFutSoundEffect();
					world_system.bEndingAnimation = false;
					bCracking = false;
					bCrackingTime = 0.0f;
					renderer_system.bCrackedGlass = false;
					screen.shiftamount = 0.0f;
					registry.GlobalWorldCheck.components[0].InFuture = true;
				}
			}
			// end credits
			else if (renderer_system.bRenderingExternalCredits || renderer_system.bRenderingTeamCredits)
			{
				Entity& PlayerEntity = registry.players.entities[0];
				Position& pos = registry.positions.get(PlayerEntity);
				Movement& m = registry.movements.get(PlayerEntity);
				pos.position.x = 8.0f * GRID_CELL_WIDTH_PX;

				if (pos.position.y >= 4.5 * GRID_CELL_HEIGHT_PX && !world_system.bShouldKeepFalling)
				{
					m.velocity = vec2(0.0f);
					pos.position.y = 4.5 * GRID_CELL_HEIGHT_PX;
				}
			}
			physics_system.step(elapsed_ms);
			readable_system.step();
			world_system.handle_collisions(elapsed_ms);
			world_system.step(elapsed_ms);
			ai_system.step(elapsed_ms);
			light_system.step();
			if (bCrackingTime > 10000.0f)
			{
				if (registry.screenStates.components[0].stuckInWall == false)
				{
					world_system.PlayStuckSoundEffect();
				}
				registry.screenStates.components[0].stuckInWall = true;
			}
			if (bCrackingTime > 12000.0f)
			{
				registry.screenStates.components[0].stuckInWall = false;
			}
			particle_system.step(elapsed_ms);
		}
		renderer_system.draw(game_screen);
	}

	return EXIT_SUCCESS;
}
