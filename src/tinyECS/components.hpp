#pragma once
#include "common.hpp"
#include <vector>
#include <unordered_map>
#include "../ext/stb_image/stb_image.h"

// used for lighting up the vignette
struct LightUp
{
	float LightupTime_ms = 0.0f;
	float MaxLightupTime_ms = 2000.0f;
	float LightupAmount = 0.0f;
};

// All data relevant to the shape and motion of entities
struct Position {
	vec2  position = { 0, 0 };
	float angle    = 0;
	vec2  scale    = { 10, 10 };
};

struct Movement {
	vec2  velocity = { 0, 0 };
};

// Stucture to store collision information
struct Collision
{
	// Note, the first object is stored in the ECS container.entities
	Entity other; // the second object involved in the collision
	Collision(Entity& other) { this->other = other; };
};

// Data structure for toggling debug mode
struct Debug {
	bool in_debug_mode = 0;
	bool in_freeze_mode = 0;
};
extern Debug debugging;

enum class SCREEN_TEXTURE_ASSET_ID {
	Cracked_Glass = 0,
	LEVEL0 = Cracked_Glass + 1,
	LEVEL0A = LEVEL0 + 1,
	LEVEL1 = LEVEL0A + 1,
	LEVEL1A = LEVEL1 + 1,
	LEVEL2 = LEVEL1A + 1,
	LEVEL2A = LEVEL2 + 1,
	LEVEL3 = LEVEL2A + 1,
	LEVEL3A = LEVEL3 + 1,
	LEVEL4 = LEVEL3A + 1,
	LEVEL4A = LEVEL4 + 1,
	LEVEL5 = LEVEL4A + 1,
	LEVEL5A = LEVEL5 + 1,
	LEVEL6 = LEVEL5A + 1,
	LEVEL6A = LEVEL6 + 1,
	LEVEL7 = LEVEL6A + 1,
	LEVEL7A = LEVEL7 + 1,
	LEVEL8 = LEVEL7A + 1,
	LEVEL8A = LEVEL8 + 1,
	LEVEL9 = LEVEL8A + 1,
	LEVEL9A = LEVEL9 + 1,
	LEVEL10 = LEVEL9A + 1,
	LEVEL10A = LEVEL10 + 1,
	LEVEL11 = LEVEL10A + 1,
	LEVEL11A = LEVEL11 + 1,
	LEVEL12 = LEVEL11A + 1,
	LEVEL12A = LEVEL12 + 1,
	LEVEL13 = LEVEL12A + 1,
	LEVEL13A = LEVEL13 + 1,
	LEVEL14 = LEVEL13A + 1,
	LEVEL14A = LEVEL14 + 1,
	LEVEL15 = LEVEL14A + 1,
	LEVEL15A = LEVEL15 + 1,
	LEVEL16 = LEVEL15A + 1,
	LEVEL16A = LEVEL16 + 1,
	LEVEL17 = LEVEL16A + 1,
	LEVEL17A = LEVEL17 + 1,
	LEVEL18 = LEVEL17A + 1,
	LEVEL18A = LEVEL18 + 1,
	LEVEL19 = LEVEL18A + 1,
	LEVEL19A = LEVEL19 + 1,
	LEVEL20 = LEVEL19A + 1,
	LEVEL20A = LEVEL20 + 1,
	LEVEL21 = LEVEL20A + 1,
	LEVEL21A = LEVEL21 + 1,
	LEVEL22 = LEVEL21A + 1,
	LEVEL22A = LEVEL22 + 1,
	LEVEL23 = LEVEL22A + 1,
	LEVEL23A = LEVEL23 + 1,

	LEVEL_TEXTURE_COUNT = LEVEL23A + 1
};
const int screen_texture_count = (int)SCREEN_TEXTURE_ASSET_ID::LEVEL_TEXTURE_COUNT;

// Sets the brightness of the screen
struct ScreenState
{
	SCREEN_TEXTURE_ASSET_ID screenTexture = SCREEN_TEXTURE_ASSET_ID::LEVEL_TEXTURE_COUNT;
	float vignetteScale = 0.0f;
	vec3 vignetteCenter = vec3(0.0f, 0.0f, 1.0f);
	float Curr_Vignette_Time = 0.0f;
	float Max_Vignette_Time = 550.0f;
	float shiftamount = 0.0f;
	float CurrShiftTime_MS = 0.0f;
	float MaxShiftTime_MS = 150.0f;
	bool stuckInWall = false;
};

// A struct to refer to debugging graphics in the ECS
struct DebugComponent
{
	// Note, an empty struct has size 1
};

// used to hold grid line start and end positions
struct GridLine {
	vec2 start_pos = {  0,  0 };
	vec2 end_pos   = { 10, 10 };	// default to diagonal line
};

// A timer that will be associated to dying chicken
struct DeathTimer
{
	float counter_ms = 3000;
};

struct Particle {
	float LifeTime_ms = 1200.0f;
	float currTime_ms = 0.0f;

	glm::vec3 pos, velocity;
	float r, g, b = 0.0f; // Color
	float a = 1.0f;
	float size, angle, weight;

	float minY = 0.0f;

	float cameradistance; // *Squared* distance to the camera. if dead : -1.0f

	bool operator<(const Particle& that) const {
		// Sort in reverse order : far particles drawn first.
		return this->cameradistance > that.cameradistance;
	}
};

// Single Vertex Buffer element for non-textured meshes (coloured.vs.glsl & chicken.vs.glsl)
struct ColoredVertex
{
	vec3 position;
	vec3 color;
};

// Single Vertex Buffer element for textured sprites (textured.vs.glsl)
struct TexturedVertex
{
	vec3 position;
	vec2 texcoord;
};

// Mesh datastructure for storing vertex and index buffers
struct Mesh
{
	static bool loadFromOBJFile(std::string obj_path, std::vector<ColoredVertex>& out_vertices, std::vector<uint16_t>& out_vertex_indices, vec2& out_size);
	vec2 original_size = {1,1};
	std::vector<ColoredVertex> vertices;
	std::vector<uint16_t> vertex_indices;
};

/**
 * The following enumerators represent global identifiers refering to graphic
 * assets. For example TEXTURE_ASSET_ID are the identifiers of each texture
 * currently supported by the system.
 *
 * So, instead of referring to a game asset directly, the game logic just
 * uses these enumerators and the RenderRequest struct to inform the renderer
 * how to structure the next draw command.
 *
 * There are 2 reasons for this:
 *
 * First, game assets such as textures and meshes are large and should not be
 * copied around as this wastes memory and runtime. Thus separating the data
 * from its representation makes the system faster.
 *
 * Second, it is good practice to decouple the game logic from the render logic.
 * Imagine, for example, changing from OpenGL to Vulkan, if the game logic
 * depends on OpenGL semantics it will be much harder to do the switch than if
 * the renderer encapsulates all asset data and the game logic is agnostic to it.
 *
 * The final value in each enumeration is both a way to keep track of how many
 * enums there are, and as a default value to represent uninitialized fields.
 */

enum class TEXTURE_ASSET_ID {
	PlayerWalkingPast = 0,
	PlayerWalkingFut = PlayerWalkingPast + 1,
	PlayerIdlePast = PlayerWalkingFut + 1,
	PlayerIdleFut = PlayerIdlePast + 1,
	PlayerJumpPast = PlayerIdleFut + 1,
	PlayerJumpFut = PlayerJumpPast + 1,
	PlayerFallpast = PlayerJumpFut + 1,
	PlayerFallFut = PlayerFallpast + 1,
	CartAnimationPast = PlayerFallFut + 1,
	CartFut = CartAnimationPast + 1,
	MovingPlatformTexture = CartFut + 1,
	MoveInstructionsPast = MovingPlatformTexture + 1,
	MoveInstructionsFut = MoveInstructionsPast + 1,
	ShiftInstructionsPast = MoveInstructionsFut + 1,
	ShiftInstructionsFut = ShiftInstructionsPast + 1,
	JumpInstructionsPast = ShiftInstructionsFut + 1,
	JumpInstructionsFut = JumpInstructionsPast + 1, 
	RestartIntructionsPast = JumpInstructionsFut + 1,
	RestartIntructionsFut = RestartIntructionsPast + 1,
	TutorialInstructionsPast = RestartIntructionsFut + 1,
	TutorialInstructionsFut = TutorialInstructionsPast + 1,
	TextboxPast = TutorialInstructionsFut + 1,
	SphereNormal = TextboxPast + 1,
	MovingPlatformNormal = SphereNormal + 1,
	PauseButton = MovingPlatformNormal + 1,
	TEXTURE_COUNT = PauseButton + 1
};
const int texture_count = (int)TEXTURE_ASSET_ID::TEXTURE_COUNT;

enum class SELECT_TILE_ID {
	BASE_TILE = 0,
	MOVING_TILE = BASE_TILE + 1,
	END_TILE = MOVING_TILE + 1,
	MOVING_CART = END_TILE + 1,
	VENT_TILE = MOVING_CART + 1,
	LIGHT_TILE = VENT_TILE + 1,
	TILE_COUNT = LIGHT_TILE + 1
};
const int select_count = (int)SELECT_TILE_ID::TILE_COUNT;

enum class EFFECT_ASSET_ID {
	COLOURED = 0,
	EGG = COLOURED + 1,
	CHICKEN = EGG + 1,
	TEXTURED = CHICKEN + 1,
	VIGNETTE = TEXTURED + 1,
	PARTICLES = VIGNETTE + 1,
	LIGHT_SENSITIVE = PARTICLES + 1,
	EFFECT_COUNT = LIGHT_SENSITIVE + 1
};
const int effect_count = (int)EFFECT_ASSET_ID::EFFECT_COUNT;

enum class GEOMETRY_BUFFER_ID {
	CHICKEN = 0,
	SPRITE = CHICKEN + 1,
	EGG = SPRITE + 1,
	DEBUG_LINE = EGG + 1,
	SCREEN_TRIANGLE = DEBUG_LINE + 1,
	PARTICLE_POS_SIZE = SCREEN_TRIANGLE + 1,
	PARTICLE_COLOR = PARTICLE_POS_SIZE + 1,
	GEOMETRY_COUNT = PARTICLE_COLOR + 1
};
const int geometry_count = (int)GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;

enum class PlayerState {
	Idle = 0,
	Jumping = Idle + 1,
	Falling = Jumping + 1,
	WALKING = Falling + 1,
	GEOMETRY_COUNT = WALKING + 1
};

enum class AI_STATE_ID {
	IDLE = 0,
	MOVING_IN_RANGE = IDLE + 1, 
	MOVING_OUT_OF_RANGE = MOVING_IN_RANGE + 1,
	COUNT = MOVING_OUT_OF_RANGE + 1
};

struct RenderRequest {
	TEXTURE_ASSET_ID   used_texture  = TEXTURE_ASSET_ID::TEXTURE_COUNT;
	EFFECT_ASSET_ID    used_effect   = EFFECT_ASSET_ID::EFFECT_COUNT;
	GEOMETRY_BUFFER_ID used_geometry = GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;
};

struct Animation
{
	TEXTURE_ASSET_ID baseAnimation;
	float elapsedTime = 0.0f;
	float frameOffset = 0.0f;
	int totalFrames = 0;
	int currFrame = 0;
	float secondsPerFrame = 0.0f;
	float totalAnimCycleTime = 0.0f;
};

// Player component
struct Player
{
	PlayerState AnimState = PlayerState::Idle;
	int dir = 1;
	float acceleration;
	float maxSpeed;
	float prevFallingVelocity = 0.0f;
	bool wasFalling = false;
	bool isOnGround = false;
	bool stuckInWall = false;
};

struct Tile
{
	TEXTURE_ASSET_ID TileGraphics;
	bool Collidable;
	int GridX;
	int GridY;

	// M1: moving platform properties
	bool isMoving = false;
	vec2 startPos;
	vec2 endPos;
};

struct ExitTile
{
	int MoveToNextMap = -1;
	vec2 outPos;
};

struct FutureWorld
{

};

struct PastWorld
{

};

struct World
{
	bool InFuture;
};

// M1: entities with this component will be influenced by gravity
struct Gravity {

};

// M1: are there obstacles on left? right? top? bottom?
struct CollisionState {
	bool left;
	bool right;
	bool top;
	bool bot;
};

// drawing code
enum class GAME_SCREEN_ID {
	PLAYING = 0,
	TILE_SELECTOR = PLAYING + 1,
	LEVEL_SELECTOR = TILE_SELECTOR + 1,
	MAIN_MENU = LEVEL_SELECTOR + 1,
	READABLE_DISPLAY = MAIN_MENU + 1,
	PAUSE_MENU = READABLE_DISPLAY + 1,
	GAME_SCREEN_COUNT = PAUSE_MENU + 1
};

struct Selectable {
	SELECT_TILE_ID tile_id = (SELECT_TILE_ID)select_count;
};

struct AABBCollider
{
	vec2  position = { 0, 0 };
	vec2  positionOffset = { 0, 0 };
	vec2  scale = { 10, 10 };
};

struct Cart {
	vec2 StartingPosition;
};

struct AiState {
	AI_STATE_ID currState = AI_STATE_ID::IDLE;
	// detect approx. 2 block away
	int detectionRange = 2;
	bool restoredPast = true;
	bool restoredFuture = false;
	vec2 pastPosition;
	vec2 pastVelocity;
	vec2 futurePosition;
	vec2 lastDetectedPos;
};

struct PlayerOctagonCollider
{
	std::vector<vec2> boundingPoints = {
		vec2( -Player_BB_WIDTH * 0.3f, Player_BB_HEIGHT * 0.1f),
		vec2(Player_BB_WIDTH * 0.3f, Player_BB_HEIGHT * 0.1f),
		vec2(Player_BB_WIDTH * 0.4f, Player_BB_HEIGHT * 0.35f),
		vec2(Player_BB_WIDTH * 0.4f, Player_BB_HEIGHT * 0.75f),
		vec2(Player_BB_WIDTH * 0.333f, Player_BB_HEIGHT),
		vec2(-Player_BB_WIDTH * 0.333f, Player_BB_HEIGHT),
		vec2(-Player_BB_WIDTH * 0.4f, Player_BB_HEIGHT * 0.75f),
		vec2(-Player_BB_WIDTH * 0.4f, Player_BB_HEIGHT * 0.35f),
	};
	vec2 AttachedPosition;
};

struct TextImage {
	TEXTURE_ASSET_ID TextImage;
	int GridX;
	int GridY;

	vec2 scale;
};

struct VentTiles {
	vec2 VentStart;
	int VentLength;
	vec2 VentDir;
	float blockedLength;
	float CurrSpawnTime = 0.0f;
};

struct VentParticle
{
	glm::vec3 pos, velocity;
	float r, g, b = 0.0f; // Color
	float a = 1.0f;
	float size, angle, weight;

	float startScale;
	float endScale;

	VentTiles* vent;
};

struct MainMenuButton {
	vec2 position;
	std::string text;
	vec3 originalColor;
	vec3 hoverColor;
	vec3 greyedOutColor;
	bool isEnabled = true;
};

struct LevelSelectButton {
	vec2 position;
	int levelNum;
	vec3 originalColor;
	vec3 hoverColor;
	vec2 playerStartPos;
	bool isEnabled = true;
};

struct PauseMenuButton {
	vec2 position;
	vec3 originalColor;
	vec3 hoverColor;
	std::string text;
};

// font character structure
struct Character {
	unsigned int TextureID;  // ID handle of the glyph texture
	glm::ivec2   Size;       // Size of glyph
	glm::ivec2   Bearing;    // Offset from baseline to left/top of glyph
	unsigned int Advance;    // Offset to advance to next glyph
	char character;
};

struct Readable
{
	vec2 pos;
	float radius = 1.f;
	int readable_id;
	bool bPlayerOn;
};

struct Textbox
{
	std::vector<std::string> text;
};

struct Light
{
	vec2 Position;
};

struct PauseButton {
	vec2 position;
	vec3 originalColor;
	vec3 hoverColor;
	std::string text;
};