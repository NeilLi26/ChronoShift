#pragma once

#include "common.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/registry.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class MovingPlatformSystem
{
public:
	void step(float elapsed_ms);

	MovingPlatformSystem():
		platform_timer(0.0f)
	{
	}

private:
	// timer that keeps track of accumulated time for moving platforms
	float platform_timer;
};