#pragma once

#include "common.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/registry.hpp"

// M1: Basic Physics
// A system that applies gravity to any entity with a gravity component
class GravitySystem
{
public:
	void step(float elapsed_ms);

	GravitySystem()
	{
	}
};