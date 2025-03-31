#include <iostream>
#include "light_system.hpp"
#include "world_init.hpp"

void LightSystem::init(RenderSystem* renderer_arg) 
{
	this->renderer = renderer_arg;
}

void LightSystem::step()
{
	auto& lights_registry = registry.lights;
	auto& cart_registry = registry.carts;
	auto& positions = registry.positions;

	for (int i = 0; i < cart_registry.size(); i++)
	{
		Entity& e = cart_registry.entities[i];
		Position& p = positions.get(e);
		Light& l = lights_registry.get(e);

		l.Position = p.position;
	}

	for (int i = 0; i < lights_registry.size(); i++)
	{
		if (i > MaxLights)
			break;

		vec2 lightPosition = lights_registry.components[i].Position;
		
		// Fill the GPU buffer
		// offset of 0~3 for x,y,z position and size w
		renderer->lights_position_data[3 * i + 0] = lightPosition.x;
		renderer->lights_position_data[3 * i + 1] = WINDOW_HEIGHT_PX - lightPosition.y;
		renderer->lights_position_data[3 * i + 2] = 0.2f;
	}
}