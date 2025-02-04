#pragma once

#include "common.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "render_system.hpp"

constexpr vec3 blue = { 0.2, 0.2, 1.0 };

// invaders
Entity createPlayer(RenderSystem* renderer, vec2 position);

// particles
Entity createParticle(vec2 position, float velocityScale, float minY);

// grid lines to show tile positions
Entity createGridLine(vec2 start_pos, vec2 end_pos);

// Tile creation
Entity CreateTile(vec2 position, bool collideAble, bool bIsFuture);

// debugging red lines
Entity createLine(vec2 position, vec2 size);

// legacy
// the player
Entity createChicken(RenderSystem* renderer, vec2 position);