#pragma once
#include <vector>

#include "tiny_ecs.hpp"
#include "components.hpp"

class ECSRegistry
{
	// callbacks to remove a particular or all entities in the system
	std::vector<ContainerInterface*> registry_list;

public:
	// Manually created list of all components this game has
	// TODO: A1 add a LightUp component
	ComponentContainer<DeathTimer> deathTimers;
	ComponentContainer<Position> positions;
	ComponentContainer<Movement> movements;
	ComponentContainer<Collision> collisions;
	ComponentContainer<Player> players;
	ComponentContainer<Mesh*> meshPtrs;
	ComponentContainer<RenderRequest> TileRenderRequests;
	ComponentContainer<RenderRequest> PlayerRenderRequests;
	ComponentContainer<RenderRequest> CartRenderRequests;
	ComponentContainer<RenderRequest> TextImageRenderRequests;
	ComponentContainer<RenderRequest> LevelButtonRenderRequests;
	ComponentContainer<RenderRequest> MainMenuButtonRenderRequests;
	ComponentContainer<RenderRequest> PauseMenuRenderRequests;
	ComponentContainer<RenderRequest> PauseButtonRenderRequests;
	ComponentContainer<Animation> animations;
	ComponentContainer<ScreenState> screenStates;
	ComponentContainer<DebugComponent> debugComponents;
	ComponentContainer<vec3> colors;
	ComponentContainer<LightUp> lightUps;
	// IMPORTANT: Add any new CC's below to the registry_list
	ComponentContainer<GridLine> gridLines;
	ComponentContainer<Tile> tiles;
	ComponentContainer<Particle> particles;
	ComponentContainer<World> GlobalWorldCheck;
	ComponentContainer<FutureWorld> FutureWorldElements;
	ComponentContainer<PastWorld> PastWorldElements;
	ComponentContainer<Gravity> gravity;
	ComponentContainer<CollisionState> collisionStates;
	ComponentContainer<Tile> movingPlatforms;
	ComponentContainer<ExitTile> exitTiles;
	// Drawing
	ComponentContainer<Selectable> selectables;
	// colliders
	ComponentContainer<AABBCollider> aabbColliders;
	ComponentContainer<PlayerOctagonCollider> octColliders;
	// ai
	ComponentContainer<Cart> carts;
	ComponentContainer<AiState> aiStates;
	// tutorial
	ComponentContainer<TextImage> textImages;
	// vents
	ComponentContainer<VentTiles> vents;
	ComponentContainer<VentParticle> ventParticles;
	ComponentContainer<LevelSelectButton> levelSelectButtons;
	ComponentContainer<MainMenuButton> mainMenuButtons;
	ComponentContainer<Readable> readables;
	ComponentContainer<Textbox> textboxes;
	ComponentContainer<Light> lights;
	// 39
	ComponentContainer<PauseMenuButton> pauseMenuButtons;
	ComponentContainer<PauseButton> pauseButtons;

	// constructor that adds all containers for looping over them
	ECSRegistry()
	{
		// TODO: A1 add a LightUp component
		registry_list.push_back(&deathTimers);
		registry_list.push_back(&positions);
		registry_list.push_back(&movements);
		registry_list.push_back(&collisions);
		registry_list.push_back(&players);
		registry_list.push_back(&meshPtrs);
		registry_list.push_back(&particles);
		registry_list.push_back(&TileRenderRequests);
		registry_list.push_back(&PlayerRenderRequests);
		registry_list.push_back(&CartRenderRequests);
		registry_list.push_back(&TextImageRenderRequests);
		registry_list.push_back(&LevelButtonRenderRequests);
		registry_list.push_back(&MainMenuButtonRenderRequests);
		registry_list.push_back(&PauseMenuRenderRequests);
		registry_list.push_back(&PauseButtonRenderRequests);
		registry_list.push_back(&animations);
		registry_list.push_back(&screenStates);
		registry_list.push_back(&debugComponents);
		registry_list.push_back(&colors);
		registry_list.push_back(&lightUps);
		registry_list.push_back(&gridLines);
		registry_list.push_back(&tiles);
		registry_list.push_back(&GlobalWorldCheck);
		registry_list.push_back(&FutureWorldElements);
		registry_list.push_back(&PastWorldElements);
		registry_list.push_back(&gravity);
		registry_list.push_back(&collisionStates);
		registry_list.push_back(&movingPlatforms);
		registry_list.push_back(&exitTiles);
		registry_list.push_back(&selectables);
		registry_list.push_back(&aabbColliders);
		registry_list.push_back(&octColliders);
		registry_list.push_back(&carts);
		registry_list.push_back(&aiStates);
		registry_list.push_back(&textImages);
		registry_list.push_back(&vents);
		registry_list.push_back(&ventParticles);
		registry_list.push_back(&levelSelectButtons);
		registry_list.push_back(&mainMenuButtons);
		registry_list.push_back(&readables);
		registry_list.push_back(&textboxes);
		registry_list.push_back(&lights);
		registry_list.push_back(&pauseMenuButtons);
		registry_list.push_back(&pauseButtons);
	}

	void clear_all_components() {
		for (ContainerInterface* reg : registry_list)
			reg->clear();
	}

	void list_all_components() {
		printf("Debug info on all registry entries:\n");
		for (ContainerInterface* reg : registry_list)
			if (reg->size() > 0)
				printf("%4d components of type %s\n", (int)reg->size(), typeid(*reg).name());
	}

	void list_all_components_of(Entity e) {
		printf("Debug info on components of entity %u:\n", (unsigned int)e);
		for (ContainerInterface* reg : registry_list)
			if (reg->has(e))
				printf("type %s\n", typeid(*reg).name());
	}

	void remove_all_components_of(Entity e) {
		for (ContainerInterface* reg : registry_list)
			reg->remove(e);
	}
};

extern ECSRegistry registry;