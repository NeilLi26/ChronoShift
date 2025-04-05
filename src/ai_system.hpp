#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/registry.hpp"

class AISystem
{
public:
	void step(float elapsed_ms);

private:
	// animation predefinitions
	Animation fut =
	{
		TEXTURE_ASSET_ID::CartAnimationPast, 0.0f, 1.0f, 1, 0, 1.0f, 1.0f
	};

	Animation pastAnimation =
	{
		TEXTURE_ASSET_ID::CartAnimationPast, 0.0f, 1 / 3.0f, 3, 0, 1 / 6.0f, 1000.0f * 3 / 6.0f
	};
};