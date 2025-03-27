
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
			physics_system.step(elapsed_ms);
			readable_system.step();
			world_system.handle_collisions(elapsed_ms);
			world_system.step(elapsed_ms);
			ai_system.step(elapsed_ms);
			light_system.step();

			particle_system.step(elapsed_ms);
		}
		renderer_system.draw(game_screen);
	}

	return EXIT_SUCCESS;
}
