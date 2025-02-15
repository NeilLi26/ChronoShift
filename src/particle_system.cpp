#include <iostream>
#include "particle_system.hpp"
#include "world_init.hpp"

ParticleSystem::ParticleSystem()
{
	rng = std::default_random_engine(std::random_device()());
}

void ParticleSystem::init(RenderSystem* renderer_arg) 
{
	this->renderer = renderer_arg;
}

void ParticleSystem::step(float elapsed_ms)
{
	(void)elapsed_ms; // placeholder to silence unused warning until implemented
	auto& particle_registry = registry.particles;
	auto& position_registry = registry.positions;

	std::vector<Entity> ParticlesToRemove;

	for (int i = 0; i < particle_registry.size(); i++)
	{
		Particle& p = particle_registry.components[i];
		Entity& e = particle_registry.entities[i];
		p.currTime_ms += elapsed_ms;

		if (p.currTime_ms > p.LifeTime_ms)
		{
			ParticlesToRemove.push_back(std::move(e));
		}
		else
		{
			if (p.pos.y < p.minY)
			{
				p.velocity += vec3(0.0f, GRAVITY * elapsed_ms, 0.0f);
				p.pos += p.velocity * elapsed_ms;
				float alpha = (p.LifeTime_ms - p.currTime_ms) / p.LifeTime_ms;
				p.a = alpha;
			}
			else
			{
				p.velocity.y = 0.0f;
			}
		}
	}

	for (int i = 0; i < ParticlesToRemove.size(); i++)
	{
		registry.remove_all_components_of(ParticlesToRemove[i]);
	}

	for (int i = 0; i < particle_registry.size(); i++)
	{
		Particle& p = particle_registry.components[i];

		// Fill the GPU buffer
		renderer->particle_position_size_data[4 * i + 0] = p.pos.x;
		renderer->particle_position_size_data[4 * i + 1] = p.pos.y;
		renderer->particle_position_size_data[4 * i + 2] = p.pos.z;

		renderer->particle_position_size_data[4 * i + 3] = p.size;

		renderer->particle_color_data[4 * i + 0] = p.r;
		renderer->particle_color_data[4 * i + 1] = p.g;
		renderer->particle_color_data[4 * i + 2] = p.b;
		renderer->particle_color_data[4 * i + 3] = p.a;
	}
}