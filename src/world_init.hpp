#pragma once

#include "common.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "render_system.hpp"

constexpr vec3 blue = { 0.2, 0.2, 1.0 };

// invaders
Entity createPlayer(RenderSystem* renderer, vec2 position);

// particles
Particle& createParticle(vec2 position, vec2 velocity = vec2(0.0, 0.0), float minY = 0.0f, vec3 inColor = vec3(1.0f, 0.0f, 0.0f), float scale = 1.0f);

// grid lines to show tile positions
Entity createGridLine(vec2 start_pos, vec2 end_pos);

// Tile creation
Entity CreateTile(vec2 position, bool collideAble, bool bIsFuture, int moveToNextMap = -1, bool isMoving = false);
