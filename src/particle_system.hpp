#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/registry.hpp"
#include <random>

class ParticleSystem
{
public:
	ParticleSystem();
	void init(RenderSystem* renderer);
	void step(float elapsed_ms);

private:
	RenderSystem* renderer;

	std::default_random_engine rng;
	std::uniform_real_distribution<float> uniform_dist; // number between 0..1
};