#include "world_init.hpp"
#include "tinyECS/registry.hpp"
#include <iostream>

// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! TODO A1: implement grid lines as gridLines with renderRequests and colors
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
Entity createGridLine(vec2 start_pos, vec2 end_pos)
{
	auto entity = Entity();

	// TODO A1: create a gridLine component
	// Done
	GridLine& gridline = registry.gridLines.emplace(entity);
	gridline.start_pos = start_pos;
	gridline.end_pos = end_pos;

	// re-use the "DEBUG_LINE" renderRequest
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);
	
	// TODO A1: grid line color (choose your own color)
	// Done
	vec3& color = registry.colors.emplace(entity);
	color = vec3(0.2f, 0.2f, 1.0f);

	return entity;
}

Entity CreateTile(vec2 position, bool collideAble, bool bIsFuture)
{
	auto entity = Entity();

	// TODO A1: create a gridLine component
	// Done
	Tile& t = registry.tiles.emplace(entity);
	t.Collidable = collideAble;
	vec3& color = registry.colors.emplace(entity);

	if (collideAble)
	{
		auto& motion = registry.motions.emplace(entity);
		motion.angle = 0.f;
		motion.velocity = { 0.0f, 0.0f };
		motion.position = position;
		motion.scale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX });

		// re-use the "DEBUG_LINE" renderRequest
		registry.renderRequests.insert(
			entity,
			{
				TEXTURE_ASSET_ID::TEXTURE_COUNT,
				EFFECT_ASSET_ID::EGG,
				GEOMETRY_BUFFER_ID::DEBUG_LINE
			}
		);

	}

	// future logic
	if (bIsFuture)
	{
		color = vec3(0.2f, 0.2f, 1.0f);
		registry.FutureWorldElements.emplace(entity);
	}
	else
	{
		color = vec3(1.0f, 0.2f, 0.2f);
		registry.PastWorldElements.emplace(entity);
	}

	return entity;
}

Entity createParticle(vec2 position, float velocityScale, float minY)
{
	auto entity = Entity();

	Particle& p = registry.particles.emplace(entity);
	p.minY = minY;

	auto& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { -PARTICLE_SPEED * (1 - std::abs(velocityScale)), PARTICLE_SPEED * velocityScale};
	motion.position = position;
	motion.scale = vec2({ PARTICLE_WIDTH, PARTICLE_WIDTH });

	// re-use the "DEBUG_LINE" renderRequest
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);

	vec3& color = registry.colors.emplace(entity);
	color = vec3(1.0f, 0.0f, 0.0f);

	return entity;
}

// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! TODO A1: implement grid lines as gridLines with renderRequests and colors
// !!! Done
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
Entity createPlayer(RenderSystem* renderer, vec2 position)
{
	// reserve an entity
	auto entity = Entity();

	// invader
	Player& p = registry.players.emplace(entity);
	p.maxSpeed = 60.0f;
	p.acceleration = 30.0f;

	// store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// TODO A1: initialize the position, scale, and physics components
	// Done
	auto& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0.0f, 0.0f };
	motion.position = position;

	// resize, set scale to negative if you want to make it face the opposite way
	// motion.scale = vec2({ -INVADER_BB_WIDTH, INVADER_BB_WIDTH });
	motion.scale = vec2({ Player_BB_WIDTH, Player_BB_HEIGHT });

	// M1: add gravity to player
	auto& gravity = registry.gravity.emplace(entity);

	// create an (empty) Bug component to be able to refer to all bug
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::INVADERFrame1,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	// player exists in both worlds
	registry.FutureWorldElements.emplace(entity);
	registry.PastWorldElements.emplace(entity);

	// add animation
	auto& animation = registry.animations.emplace(entity);

	return entity;
}

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	registry.renderRequests.insert(
		entity,
		{
			// usage TEXTURE_COUNT when no texture is needed, i.e., an .obj or other vertices are used instead
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);

	// Create motion
	Motion& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, 0 };
	motion.position = position;
	motion.scale = scale;

	registry.debugComponents.emplace(entity);
	return entity;
}

// LEGACY
Entity createChicken(RenderSystem* renderer, vec2 pos)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::CHICKEN);
	registry.meshPtrs.emplace(entity, &mesh);

	// Setting initial motion values
	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = { 0.f, 0.f };
	motion.scale = mesh.original_size * 300.f;
	motion.scale.y *= -1; // point front to the right

	// create an (empty) Chicken component to be able to refer to all towers
	registry.players.emplace(entity);
	registry.renderRequests.insert(
		entity,
		{
			// usage TEXTURE_COUNT when no texture is needed, i.e., an .obj or other vertices are used instead
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::CHICKEN,
			GEOMETRY_BUFFER_ID::CHICKEN
		}
	);

	return entity;
}