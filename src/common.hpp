#pragma once

// stlib
#include <fstream> // stdout, stderr..
#include <string>
#include <tuple>
#include <vector>
#include <windows.h>
#include <string>
#include <iostream>
#include <filesystem>

// glfw (OpenGL)
#define NOMINMAX
#include <gl3w.h>
#include <GLFW/glfw3.h>

// The glm library provides vector and matrix operations as in GLSL
#include <glm/vec2.hpp>				// vec2
#include <glm/ext/vector_int2.hpp>  // ivec2
#include <glm/vec3.hpp>             // vec3
#include <glm/mat3x3.hpp>           // mat3
using namespace glm;

#include "tinyECS/tiny_ecs.hpp"

// Simple utility functions to avoid mistyping directory name
// audio_path("audio.ogg") -> data/audio/audio.ogg
// Get defintion of PROJECT_SOURCE_DIR from:
//#include "../ext/project_path.hpp"


const std::string PROJECT_SOURCE_DIR = []() -> std::string {
	char buffer[MAX_PATH];
	GetModuleFileNameA(NULL, buffer, MAX_PATH);
	std::string fullPath(buffer);
	std::cout << std::filesystem::path(fullPath).parent_path().parent_path().parent_path().parent_path().string() + "/" << std::endl;
	return std::filesystem::path(fullPath).parent_path().parent_path().parent_path().parent_path().string() + "/";
	}();

inline std::string data_path() { return PROJECT_SOURCE_DIR + "data"; };
inline std::string shader_path(const std::string& name) { return PROJECT_SOURCE_DIR + "/shaders/" + name;};
inline std::string textures_path(const std::string& name) {return data_path() + "/textures/" + std::string(name);};
inline std::string audio_path(const std::string& name) {return data_path() + "/audio/" + std::string(name);};
inline std::string mesh_path(const std::string& name) {return data_path() + "/meshes/" + std::string(name);};

//
// game constants
//
const float WINDOW_SCALE_PX = 1.5f;
const int WINDOW_WIDTH_PX = 840 * WINDOW_SCALE_PX;
const int WINDOW_HEIGHT_PX = 600 * WINDOW_SCALE_PX;

const int GRID_CELL_WIDTH_PX = 60 * WINDOW_SCALE_PX;
const int GRID_CELL_HEIGHT_PX = 60 * WINDOW_SCALE_PX;
const int GRID_LINE_WIDTH_PX = 2 * WINDOW_SCALE_PX;

const int NUM_GRIDS_HORIZONTAL = WINDOW_WIDTH_PX / GRID_CELL_WIDTH_PX;
const int NUM_GRIDS_VERTICAL = WINDOW_HEIGHT_PX / GRID_CELL_HEIGHT_PX;
const int NUM_GRIDS = NUM_GRIDS_HORIZONTAL * NUM_GRIDS_VERTICAL;

const int TOWER_TIMER_MS = 1000;	// number of milliseconds between tower shots
const int MAX_TOWERS_START = 5;

const float PLAYER_MAX_SPEED = 200.0f * WINDOW_SCALE_PX;
const float PLAYER_ACCELERATION = 30.0f * WINDOW_SCALE_PX;

// Particles
const float PARTICLE_WIDTH = 8.0f * WINDOW_SCALE_PX;
const float PARTICLE_SPEED = 150.0f * WINDOW_SCALE_PX;
const int NUM_PARTICLES = 20;

// These are hard coded to the dimensions of the entity's texture

// invaders are 64x64 px, but cells are 60x60
const float Player_BB_WIDTH = (float)GRID_CELL_WIDTH_PX;
const float Player_BB_HEIGHT = (float)GRID_CELL_HEIGHT_PX;

// towers are 64x64 px, but cells are 60x60
const float TOWER_BB_WIDTH = (float)GRID_CELL_WIDTH_PX;
const float TOWER_BB_HEIGHT = (float)GRID_CELL_HEIGHT_PX;

// Animation Tech
const float FRAME_DURATION = 42.0f;
const int NUM_FRAMES = 48;
const int TOTAL_ANIM_CYCLE_TIME = FRAME_DURATION * NUM_FRAMES;

// invaders are 64x64 px, but cells are 60x60
const float Projectile_BB_RAD = (float)GRID_CELL_WIDTH_PX / 2.0f;

// gravity and jump strength
const float GRAVITY = 1098.0f * WINDOW_SCALE_PX;
const float JUMP_STRENGTH = -400.0f * WINDOW_SCALE_PX;
const float MAX_COYOTE_TIME = 110.0f;

// AI
const float AI_ENTITY_SPEED = 60.f * WINDOW_SCALE_PX;

// particles
constexpr int MaxParticles = 4000;
constexpr float VentSpawnTime = 25.0f;

// lights
constexpr int MaxLights = 10;

// reminder
constexpr float Time_To_Remind = 10000.0f;

// platform
const float PLATFORM_CYCLE_TIME_SECONDS = 2.5f;

const vec3 GREYED_OUT_COLOR = vec3((100.f / 255.f), (100.f / 255.f), (122.f / 255.f));

const vec3 ENABLED_COLOUR = vec3((16.f / 255.f), (62.f / 255.f), (122.f / 255.f));
const vec3 HOVER_COLOUR = vec3((31.f / 255.f), (90.f / 255.f), (139.f / 255.f));


// sound volume
const int MAX_VOLUME = 128;

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// The 'Transform' component handles transformations passed to the Vertex shader
// (similar to the gl Immediate mode equivalent, e.g., glTranslate()...)
// We recommend making all components non-copyable by derving from ComponentNonCopyable
struct Transform {
	mat3 mat = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f}, { 0.f, 0.f, 1.f} }; // start with the identity
	void scale(vec2 scale);
	void rotate(float radians);
	void translate(vec2 offset);
};
// lerping functions
vec3 LerpVec3(vec3 start, vec3 end, float currTime, float Maxtime);
float LerpFloat(float start, float end, float currTime, float Maxtime);

bool gl_has_errors();
