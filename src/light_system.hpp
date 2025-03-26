#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/registry.hpp"
#include <random>

class LightSystem
{
public:
	void init(RenderSystem* renderer);
	void step();

private:
	RenderSystem* renderer;
};