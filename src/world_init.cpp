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
	registry.TileRenderRequests.insert(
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
Entity CreateTile(vec2 position, vec2 exitlocation, vec2 starPos, vec2 endPos, bool collideAble, bool bIsFuture, int moveToNextMap, bool isMoving)
{
	auto entity = Entity();

	// TODO A1: create a gridLine component
	// Done
	Tile& t = registry.tiles.emplace(entity);
	t.Collidable = collideAble;
	vec3& color = registry.colors.emplace(entity);

	AABBCollider& collider = registry.aabbColliders.emplace(entity);
	collider.position = position;
	collider.scale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX });

	if (moveToNextMap != -1)
	{
		ExitTile& exit = registry.exitTiles.emplace(entity);
		exit.MoveToNextMap = moveToNextMap;
		exit.outPos = exitlocation;
	}

	if (collideAble)
	{
		auto& transform = registry.positions.emplace(entity);
		transform.angle = 0.f;
		transform.position = position;
		transform.scale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX });

		if (moveToNextMap == -1 && !isMoving) {
			// re-use the "DEBUG_LINE" renderRequest
			registry.TileRenderRequests.insert(
				entity,
				{
					TEXTURE_ASSET_ID::TEXTURE_COUNT,
					EFFECT_ASSET_ID::EGG,
					GEOMETRY_BUFFER_ID::DEBUG_LINE
				}
			);
		}

	}

	if (isMoving)
	{
		registry.TileRenderRequests.insert(
			entity,
			{
				TEXTURE_ASSET_ID::MovingPlatformTexture,
				EFFECT_ASSET_ID::LIGHT_SENSITIVE,
				GEOMETRY_BUFFER_ID::SPRITE
			}
		);
		color = vec3(1.0f, 1.0f, 1.0f);
		registry.PastWorldElements.emplace(entity);
	}
	else
	{
		// future logic
		if (bIsFuture)
		{
			color = vec3(1.0f, 0.2f, 0.2f);
			registry.FutureWorldElements.emplace(entity);
		}
		else
		{
			color = vec3(0.2f, 0.2f, 1.0f);
			registry.PastWorldElements.emplace(entity);
		}
	}

	/*if (moveToNextMap != -1)
	{
		color = vec3(0.5, 0.5, 0.5);
	}*/

	// M1: moving platform logic
	t.isMoving = isMoving;
	if (t.isMoving) {
		t.startPos = starPos;
		t.endPos = endPos;  // moves 3 tiles right
		registry.movingPlatforms.emplace(entity);
	}

	return entity;
}

Entity CreateVent(vec2 position, uint Height, vec2 ventDir)
{
	auto entity = Entity();

	VentTiles& vt = registry.vents.emplace(entity);
	vt.VentStart = position;
	vt.VentLength = Height;
	vt.VentDir = ventDir;
	vt.blockedLength = Height * GRID_CELL_HEIGHT_PX;

	return entity;
}

Entity CreateCart(vec2 position)
{
	auto entity = Entity();

	// need position and movement, collidable

	Cart& c = registry.carts.emplace(entity);
	c.StartingPosition = position;

	auto& ai = registry.aiStates.emplace(entity);
	ai.lastDetectedPos = position;
	ai.pastPosition = position;
	ai.futurePosition = position;

	auto& gravity = registry.gravity.emplace(entity);

	AABBCollider& collider = registry.aabbColliders.emplace(entity);
	collider.position = position;
	// TODO: fix the collisions:
	collider.scale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX});
	collider.positionOffset = vec2(0.0f);
	auto& collisionState = registry.collisionStates.emplace(entity);

	vec3& color = registry.colors.emplace(entity);
	auto& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = position;
	transform.scale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX });

	auto& movement = registry.movements.emplace(entity);
	movement.velocity = { 0.0f, 0.0f };

	registry.CartRenderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::CartAnimationPast,
			EFFECT_ASSET_ID::LIGHT_SENSITIVE,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	//color = vec3(0.5f, 0.5f, 0.5f);
	color = vec3(1.0f);
	registry.FutureWorldElements.emplace(entity);
	registry.PastWorldElements.emplace(entity);

	// add light
	Light& light = registry.lights.emplace(entity);
	light.Position = position;

	// add animation
	auto& animation = registry.animations.emplace(entity);
	animation = {
		TEXTURE_ASSET_ID::CartAnimationPast, 0.0f, 1 / 3.0f, 3, 0, 1 / 6.0f, 1000.0f * 3 / 6.0f
	};
	return entity;
}

Entity CreateSelectableTile(vec2 position, vec3 InColor, SELECT_TILE_ID select_id)
{
	auto entity = Entity();

	vec3& color = registry.colors.emplace(entity);
	color = InColor;

	auto& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = position;
	transform.scale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX });

	Selectable& s = registry.selectables.emplace(entity);
	s.tile_id = select_id;

	registry.TileRenderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);

	return entity;
}

Particle& createParticle(vec2 position, vec2 velocity, float minY, vec3 inColor, float scale)
{
	auto entity = Entity();

	Particle& p = registry.particles.emplace(entity);
	p.minY = minY;

	// velocity and position setting
	p.pos = vec3(position, -20.0f);
	p.velocity = vec3(velocity, 0.0f);
	p.size = PARTICLE_WIDTH * scale;

	// color setting
	p.r = inColor.r;
	p.g = inColor.g;
	p.b = inColor.b;
	p.a = 1.0f;
	registry.FutureWorldElements.emplace(entity);

	return p;
}

VentParticle& createVentParticle(vec2 position, vec3 inColor, float startScale, float endScale, VentTiles& vent, vec2 ventDir)
{
	auto entity = Entity();

	VentParticle& p = registry.ventParticles.emplace(entity);
	p.vent = &vent;
	p.startScale = startScale;
	p.endScale = endScale;

	// velocity and position setting
	p.pos = vec3(position, -20.0f);
	p.velocity = JUMP_STRENGTH * vec3(ventDir.x, ventDir.y, 0.0f);
	p.size = PARTICLE_WIDTH * startScale;

	// color setting
	p.r = inColor.r;
	p.g = inColor.g;
	p.b = inColor.b * 1.2f;
	p.a = 0.7f;
	registry.PastWorldElements.emplace(entity);

	return p;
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
	p.maxSpeed = PLAYER_MAX_SPEED;
	p.acceleration = PLAYER_ACCELERATION;

	// collision
	AABBCollider& collider = registry.aabbColliders.emplace(entity);
	collider.position = position;
	collider.scale = vec2({ Player_BB_WIDTH * 0.8, Player_BB_HEIGHT * 0.9 });
	collider.positionOffset = vec2({ 0, Player_BB_HEIGHT * 0.54f});

	// mesh collision
	PlayerOctagonCollider& octCollider = registry.octColliders.emplace(entity);
	octCollider.AttachedPosition = position;

	// store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = position;
	transform.scale = vec2({ Player_BB_WIDTH * 2, Player_BB_HEIGHT * 2});


	auto& movement = registry.movements.emplace(entity);
	movement.velocity = {0.0f, 0.0f };

	// M1: add gravity to player
	auto& gravity = registry.gravity.emplace(entity);

	auto& collisionState = registry.collisionStates.emplace(entity);

	// create an (empty) Bug component to be able to refer to all bug
	registry.PlayerRenderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::PlayerIdlePast,
			EFFECT_ASSET_ID::LIGHT_SENSITIVE,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	// player exists in both worlds
	registry.FutureWorldElements.emplace(entity);
	registry.PastWorldElements.emplace(entity);

	// add animation
	auto& animation = registry.animations.emplace(entity);
	animation = {
		TEXTURE_ASSET_ID::PlayerIdlePast, 0.0f, 1 / 96.0f, 96, 0, 1 / 24.0f, 1000.0f * 96 / 24.0f
	};

	return entity;
}

Entity CreateTextImage(vec2 position, vec2 scale, TEXTURE_ASSET_ID texture_asset_id, bool bIsFuture)
{
	auto entity = Entity();

	TextImage& t = registry.textImages.emplace(entity);
	t.GridX = position.x;
	t.GridY = position.y;
	t.scale = scale;
	t.TextImage = texture_asset_id;

	Position& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = position;
	transform.scale = scale;

	registry.TextImageRenderRequests.insert(
		entity,
		{
			t.TextImage,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	if (bIsFuture)
	{
		registry.FutureWorldElements.emplace(entity);
	}
	else
	{
		registry.PastWorldElements.emplace(entity);
	}

	return entity;
}

Entity CreateLevelSelectButton(vec2 position, int levelNum, vec2 playerStartPos, vec2 scale, bool isEnabled) {
	auto entity = Entity();
	LevelSelectButton& button = registry.levelSelectButtons.emplace(entity);
	button.position = position;
	button.levelNum = levelNum;
	button.playerStartPos = playerStartPos;
	button.isEnabled = isEnabled;

	vec3& color = registry.colors.emplace(entity);
	if (isEnabled) {
		color = vec3((16.f / 255.f), (62.f / 255.f), (122.f / 255.f));
		button.originalColor = color;
		button.hoverColor = vec3((31.f / 255.f), (90.f / 255.f), (139.f / 255.f));
	}
	else {
		color = GREYED_OUT_COLOR;
		button.originalColor = color;
		button.hoverColor = color;
	}



	auto& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = position;
	transform.scale = scale;

	registry.LevelButtonRenderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);

	return entity;
}

Entity createMainMenuButton(vec2 position, vec2 scale, std::string text) {
	auto entity = Entity();

	MainMenuButton& button = registry.mainMenuButtons.emplace(entity);
	button.position = position;
	button.text = text;

	vec3& color = registry.colors.emplace(entity);
	color = vec3((16.f / 255.f), (62.f / 255.f), (122.f / 255.f));
	button.originalColor = color;
	button.greyedOutColor = vec3((100.f / 255.f), (100.f / 255.f), (122.f / 255.f));
	button.hoverColor = vec3((31.f / 255.f), (90.f / 255.f), (139.f / 255.f));

	auto& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = position;
	transform.scale = scale;

	registry.MainMenuButtonRenderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);

	return entity;
}

Entity CreatePauseMenuButton(vec2 position, vec2 scale, std::string text) {
	auto entity = Entity();
	PauseMenuButton& button = registry.pauseMenuButtons.emplace(entity);
	button.position = position;
	button.text = text;

	vec3& color = registry.colors.emplace(entity);
	color = vec3((16.f / 255.f), (62.f / 255.f), (122.f / 255.f));
	button.originalColor = color;
	button.hoverColor = vec3((31.f / 255.f), (90.f / 255.f), (139.f / 255.f));

	auto& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = position;
	transform.scale = scale;

	registry.PauseMenuRenderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);

	return entity;
}

Entity CreateReadable(vec2 position, int readable_id, float radius)
{
	auto entity = Entity();

	Readable& readable = registry.readables.emplace(entity);
	readable.pos = position;
	readable.radius = radius;
	readable.readable_id = readable_id;
	readable.bPlayerOn = false;

	return entity;
}

Entity CreateTextbox()
{
	auto entity = Entity();

	Textbox& textbox = registry.textboxes.emplace(entity);

	return entity;
}

Entity CreateLight(vec2 position)
{
	auto entity = Entity();

	Light& light = registry.lights.emplace(entity);
	light.Position = position;

	return entity;
}

Entity CreatePauseButton() {
	auto entity = Entity();
	vec2 buttonPosition = vec2(GRID_CELL_WIDTH_PX * 0.5f, GRID_CELL_HEIGHT_PX * 0.5f);

	PauseButton& button = registry.pauseButtons.emplace(entity);
	button.position = buttonPosition;

	vec3& color = registry.colors.emplace(entity);
	color = vec3((204.f / 255.f), (202.f / 255.f), (202.f / 255.f));
	button.originalColor = color;
	button.hoverColor = vec3((235.f / 255.f), (232.f / 255.f), (232.f / 255.f));

	auto& transform = registry.positions.emplace(entity);
	transform.angle = 0.f;
	transform.position = buttonPosition;
	transform.scale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX });

	registry.PauseButtonRenderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::PauseButton,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	return entity;
}
