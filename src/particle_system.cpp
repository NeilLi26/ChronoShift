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
	auto& particle_registry = registry.particles;
	auto& vent_particle_registry = registry.ventParticles;
	auto& vents_registry = registry.vents;
	float step_seconds = elapsed_ms / 1000.f;
	std::vector<Entity> ParticlesToRemove;

	// spawning particles for vents
	for (int i = 0; i < vents_registry.size(); i++)
	{
		VentTiles& vent = vents_registry.components[i];
		vent.CurrSpawnTime += elapsed_ms;

		if (vent.CurrSpawnTime > VentSpawnTime)
		{
			vent.CurrSpawnTime = uniform_dist(rng) * 25.0f;
			uint SpawnAmount = uniform_dist(rng) * 4 + 2;
			for (uint j = 0; j < SpawnAmount; j++)
			{
				float positionOffset = (uniform_dist(rng) - 0.5f ) * GRID_CELL_WIDTH_PX;
				float colorGradient = uniform_dist(rng) * 0.4f + 0.4f;
				float startScale = uniform_dist(rng) * 0.5f + 1.25f;
				float endScale = uniform_dist(rng) * 0.5f + 0.75f;

				vec2 Offset = vec2(positionOffset, GRID_CELL_HEIGHT_PX * 0.5f * vent.VentDir.y);
				/*if (vent.VentDir.x == 0)
				{
					Offset = vec2(positionOffset, GRID_CELL_HEIGHT_PX * 0.5f * vent.VentDir.y);
				}
				else
				{
					Offset = vec2(-GRID_CELL_WIDTH_PX * 0.5f * vent.VentDir.x, positionOffset);
				}*/
				createVentParticle(vent.VentStart + Offset, vec3(colorGradient), startScale, endScale, vent, vent.VentDir);
			}
		}
		
	}

	// vent particle updating
	for (int i = 0; i < vent_particle_registry.size(); i++)
	{
		VentParticle& vp = vent_particle_registry.components[i];
		Entity& e = vent_particle_registry.entities[i];
		VentTiles* v = vp.vent;

		if ((vp.velocity.x == 0 && std::abs(vp.pos.y - v->VentStart.y) > std::abs(vp.vent->blockedLength)) || 
			(vp.velocity.y == 0 && std::abs(vp.pos.x - v->VentStart.x) > std::abs(vp.vent->blockedLength)))
		{
			ParticlesToRemove.push_back(std::move(e));
		}
		else
		{
			vp.pos += vp.velocity * elapsed_ms * 0.001f;
			float CurrAlpha = std::abs(v->VentStart.y - vp.pos.y) / GRID_CELL_HEIGHT_PX;
			/*if (vp.velocity.x == 0)
			{
				CurrAlpha = (v->VentStart.y - vp.pos.y) / GRID_CELL_HEIGHT_PX;
			}
			else
			{
				CurrAlpha = (v->VentStart.x - vp.pos.x) / GRID_CELL_WIDTH_PX;
			}*/
			vp.size = LerpFloat(vp.startScale, vp.endScale, CurrAlpha, v->VentLength) * PARTICLE_WIDTH;
		}
	}

	// walking particle updating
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
				p.velocity += vec3(0.0f, GRAVITY * step_seconds * 0.001f, 0.0f);
				p.pos += p.velocity * elapsed_ms;
			}
			else
			{
				p.velocity.y = 0.0f;
			}
			p.a = LerpFloat(1.0f, 0.0f, p.currTime_ms, p.LifeTime_ms);
		}
	}

	for (int i = 0; i < ParticlesToRemove.size(); i++)
	{
		registry.remove_all_components_of(ParticlesToRemove[i]);
	}

	// Buffer feeding
	for (int i = 0; i < particle_registry.size(); i++)
	{
		if (i > MaxParticles)
			break;
		Particle& p = particle_registry.components[i];

		// Fill the GPU buffer
		// offset of 0~3 for x,y,z position and size w
		renderer->walking_particle_position_size_data[4 * i + 0] = p.pos.x;
		renderer->walking_particle_position_size_data[4 * i + 1] = p.pos.y;
		renderer->walking_particle_position_size_data[4 * i + 2] = p.pos.z;
		renderer->walking_particle_position_size_data[4 * i + 3] = p.size;

		//offset of 0~3 for r,g,b, color and alpha a
		renderer->walking_particle_color_data[4 * i + 0] = p.r;
		renderer->walking_particle_color_data[4 * i + 1] = p.g;
		renderer->walking_particle_color_data[4 * i + 2] = p.b;
		renderer->walking_particle_color_data[4 * i + 3] = p.a;
	}

	for (int i = 0; i < vent_particle_registry.size(); i++)
	{
		if (i > MaxParticles)
			break;
		VentParticle& p = vent_particle_registry.components[i];
		
		// Fill the GPU buffer
		// offset of 0~3 for x,y,z position and size w
		renderer->vent_particle_position_size_data[4 * i + 0] = p.pos.x;
		renderer->vent_particle_position_size_data[4 * i + 1] = p.pos.y;
		renderer->vent_particle_position_size_data[4 * i + 2] = p.pos.z;
		renderer->vent_particle_position_size_data[4 * i + 3] = p.size;

		//offset of 0~3 for r,g,b, color and alpha a
		renderer->vent_particle_color_data[4 * i + 0] = p.r;
		renderer->vent_particle_color_data[4 * i + 1] = p.g;
		renderer->vent_particle_color_data[4 * i + 2] = p.b;
		renderer->vent_particle_color_data[4 * i + 3] = p.a;
	}
}