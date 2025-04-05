#pragma once

#include "common.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "render_system.hpp"

constexpr vec3 blue = { 0.2, 0.2, 1.0 };

// invaders
Entity createPlayer(RenderSystem* renderer, vec2 position);

// particles
Particle& createParticle(vec2 position, vec2 velocity = vec2(0.0, 0.0), float minY = 0.0f, vec3 inColor = vec3(1.0f, 0.0f, 0.0f), float scale = 1.0f);
VentParticle& createVentParticle(vec2 position, vec3 inColor, float startScale, float endScale, VentTiles& vent, vec2 ventDir);

// grid lines to show tile positions
Entity createGridLine(vec2 start_pos, vec2 end_pos);

// Tile creation
Entity CreateTile(vec2 position, vec2 exitLocation, vec2 starPos, vec2 endPos, bool collideAble, bool bIsFuture, int moveToNextMap = -1, bool isMoving = false);

Entity CreateSelectableTile(vec2 position, vec3 InColor, SELECT_TILE_ID select_id);

Entity CreateVent(vec2 position, uint Height, vec2 ventDir);

Entity CreateCart(vec2 position);

Entity CreateTextImage(vec2 position, vec2 scale, TEXTURE_ASSET_ID texture_asset_id, bool bIsFuture);

Entity CreateLevelSelectButton(vec2 position, int levelNum, vec2 playerStartPos, vec2 scale, bool isEnabled);

Entity CreatePauseMenuButton(vec2 position, vec2 scale, std::string text);

Entity createMainMenuButton(vec2 position, vec2 scale, std::string text);

Entity CreateReadable(vec2 position, int readable_id, float radius = 1.f);

Entity CreateTextbox();

Entity CreateLight(vec2 position);

Entity CreatePauseButton();