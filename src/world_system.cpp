// Header
#include "world_system.hpp"
#include "world_init.hpp"

// stlib
#include <cassert>
#include <sstream>
#include <iostream>

#include "physics_system.hpp"

// create the world
WorldSystem::WorldSystem() :
	max_towers(MAX_TOWERS_START),
	LevelComplete(false)
{
	// seeding rng with random device
	rng = std::default_random_engine(std::random_device()());
}

WorldSystem::~WorldSystem() {
	// Destroy music components
	if (background_music != nullptr)
		Mix_FreeMusic(background_music);
	if (chicken_dead_sound != nullptr)
		Mix_FreeChunk(chicken_dead_sound);
	if (chicken_eat_sound != nullptr)
		Mix_FreeChunk(chicken_eat_sound);
	Mix_CloseAudio();

	// Destroy all created components
	registry.clear_all_components();

	// Close the window
	glfwDestroyWindow(window);
}

// Debugging
namespace {
	void glfw_err_cb(int error, const char* desc) {
		std::cerr << error << ": " << desc << std::endl;
	}
}

// call to close the window, wrapper around GLFW commands
void WorldSystem::close_window() {
	glfwSetWindowShouldClose(window, GLFW_TRUE);
}

// World initialization
// Note, this has a lot of OpenGL specific things, could be moved to the renderer
GLFWwindow* WorldSystem::create_window() {

	///////////////////////////////////////
	// Initialize GLFW
	glfwSetErrorCallback(glfw_err_cb);
	if (!glfwInit()) {
		std::cerr << "ERROR: Failed to initialize GLFW in world_system.cpp" << std::endl;
		return nullptr;
	}

	//-------------------------------------------------------------------------
	// If you are on Linux or Windows, you can change these 2 numbers to 4 and 3 and
	// enable the glDebugMessageCallback to have OpenGL catch your mistakes for you.
	// GLFW / OGL Initialization
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);
	// CK: setting GLFW_SCALE_TO_MONITOR to true will rescale window but then you must handle different scalings
	// glfwWindowHint(GLFW_SCALE_TO_MONITOR, GL_TRUE);		// GLFW 3.3+
	glfwWindowHint(GLFW_SCALE_TO_MONITOR, GL_FALSE);		// GLFW 3.3+

	// Create the main window (for rendering, keyboard, and mouse input)
	window = glfwCreateWindow(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX, "Towers vs Invaders Assignment", nullptr, nullptr);
	if (window == nullptr) {
		std::cerr << "ERROR: Failed to glfwCreateWindow in world_system.cpp" << std::endl;
		return nullptr;
	}

	// Setting callbacks to member functions (that's why the redirect is needed)
	// Input is handled using GLFW, for more info see
	// http://www.glfw.org/docs/latest/input_guide.html
	glfwSetWindowUserPointer(window, this);
	auto key_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2, int _3) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
	auto cursor_pos_redirect = [](GLFWwindow* wnd, double _0, double _1) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_move({ _0, _1 }); };
	auto mouse_button_pressed_redirect = [](GLFWwindow* wnd, int _button, int _action, int _mods) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_button_pressed(_button, _action, _mods); };

	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);
	glfwSetMouseButtonCallback(window, mouse_button_pressed_redirect);

	return window;
}

bool WorldSystem::start_and_load_sounds() {

	//////////////////////////////////////
	// Loading music and sounds with SDL
	if (SDL_Init(SDL_INIT_AUDIO) < 0) {
		fprintf(stderr, "Failed to initialize SDL Audio");
		return nullptr;
	}

	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1) {
		fprintf(stderr, "Failed to open audio device");
		return nullptr;
	}

	background_music = Mix_LoadMUS(audio_path("music.wav").c_str());
	chicken_dead_sound = Mix_LoadWAV(audio_path("chicken_dead.wav").c_str());
	chicken_eat_sound = Mix_LoadWAV(audio_path("chicken_eat.wav").c_str());

	if (background_music == nullptr || chicken_dead_sound == nullptr || chicken_eat_sound == nullptr) {
		fprintf(stderr, "Failed to load sounds\n %s\n %s\n %s\n make sure the data directory is present",
			audio_path("music.wav").c_str(),
			audio_path("chicken_dead.wav").c_str(),
			audio_path("chicken_eat.wav").c_str());
		return nullptr;
	}
}

void WorldSystem::init(RenderSystem* renderer_arg) {

	this->renderer = renderer_arg;

	// start playing background music indefinitely
	std::cout << "Starting music..." << std::endl;
	Mix_PlayMusic(background_music, -1);

	// Set all states to default
	restart_game();
}

// Update our game world
bool WorldSystem::step(float elapsed_ms_since_last_update) {
	currFrame++;
	std::vector<Entity> EntitiesToRemove = {};

	// Updating window title with points
	std::stringstream title_ss;
	//title_ss << "Points: " << points;
	// debug info
	const auto& state = registry.collisionStates.get(registry.players.entities[0]);

	if (!SelectingNextWorld)
	{
		title_ss << "Level: " << currMap << " Collision State: " << state.top << ", " << state.bot << ", " << state.left << ", " << state.right
			<< "   In Future World: " << registry.GlobalWorldCheck.components[0].InFuture << "   FPS: " << (int)(1000.0f / elapsed_ms_since_last_update);
	}
	else
	{
		title_ss << "Current World: " << currMap << "    Tile Exit Level: " << NextTileWorld;
	}
	
	glfwSetWindowTitle(window, title_ss.str().c_str());

	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
		registry.remove_all_components_of(registry.debugComponents.entities.back());

	// referencing player
	Player& Player = registry.players.components[0];
	Entity& PlayerEntity = registry.players.entities[0];
	Movement& PlayerMovement = registry.movements.get(PlayerEntity);
	Position& PlayerPosition = registry.positions.get(PlayerEntity);

	// checking if player is falling
	if (state.bot)
	{
		Player.isOnGround = true;
	}
	else
	{
		Player.isOnGround = false;
	}

	if (state.left && state.right)
	{
		Player.stuckInWall = true;
		PlayerMovement.velocity = vec2();
	}
	else
	{
		Player.stuckInWall = false;
	}
	// states for animations
	PlayerState PrevState = Player.AnimState;
	bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;

	if (Player.isOnGround == false)
	{
		if (bShouldJump)
		{
			Player.AnimState = PlayerState::Jumping;
			bShouldJump = false;
		}
		else if ((PlayerMovement.velocity.y > 0.0f && PrevState == PlayerState::Jumping) || PlayerMovement.velocity.y > PLAYER_MAX_SPEED)
		{
			Player.AnimState = PlayerState::Falling;
		}
	}
	// actions to check if the player is moving
	else if (PlayerMovement.velocity.x != 0.0f)
	{
 		Player.AnimState = PlayerState::WALKING;

		// waling particle spawning
		if (time_since_last_particle <= 0.0f && CurrentlyInFuture && Player.isOnGround)
		{
			int numParticles = uniform_dist(rng) * 6 + 3;

			for (int i = 0; i < numParticles; i++)
			{
				float angle = (uniform_dist(rng) * 3.14f * 0.25) + 3.14f * 0.225f; // can spawn particles up to an angle of 45 degrees
				float velocityScale = -PlayerMovement.velocity.x / 1000.0f;
				vec2 particleVelocity = vec2(velocityScale * std::cos(angle), -std::sin(angle) * std::abs(velocityScale));
				float minY = PlayerPosition.position.y + Player_BB_HEIGHT;
				float sizeScale = 0.6f + (uniform_dist(rng) * 0.8f);
				vec3 color = vec3(1.0f, 0.5f, 0.5f);

				int randColor = uniform_dist(rng) * 10;

				// choosing random color
				if (randColor < 5)
				{
					// dust brown
					color = vec3(157.0f, 144.0f, 134.0f) / 255.0f;
				}
				else if (randColor < 8)
				{
					// rust
					color = vec3(158.0f, 67.0f, 6.0f) / 255.0f;
				}
				else
				{
					color = vec3(169.0f, 169.0f, 169.0f) / 255.0f;
				}

				createParticle(PlayerPosition.position + vec2(0.0f, Player_BB_HEIGHT * 0.9), particleVelocity, minY, color, sizeScale);
			}
			time_since_last_particle = walking_particle_spawn_rate_ms;
		}
	}
	else
	{
		Player.AnimState = PlayerState::Idle;
	}
	time_since_last_particle -= elapsed_ms_since_last_update;

	// spawn particles on fall
	if (Player.wasFalling)
	{
		Player.wasFalling = false;
		if (CurrentlyInFuture)
		{
			int numParticles = (uniform_dist(rng) * 3 + 3) * Player.prevFallingVelocity * 0.6f / PLAYER_MAX_SPEED;

			for (int i = 0; i < numParticles; i++)
			{
				float angle = (uniform_dist(rng) * 3.14f * 0.5) + 3.14f * 0.25f; // can spawn particles up to an angle of 45 degrees
				float velocityScale = -std::sqrt(Player.prevFallingVelocity) * 20.0f / 1000.0f;
				vec2 particleVelocity = vec2(velocityScale * 0.5f * std::cos(angle), -std::sin(angle) * std::abs(velocityScale));
				float minY = PlayerPosition.position.y + Player_BB_HEIGHT;
				float sizeScale = 0.6f + (uniform_dist(rng) * 0.8f);
				vec3 color = vec3(1.0f, 0.5f, 0.5f);

				int randColor = uniform_dist(rng) * 10;

				// choosing random color
				if (randColor < 5)
				{
					// dust brown
					color = vec3(157.0f, 144.0f, 134.0f) / 255.0f;
				}
				else if (randColor < 8)
				{
					// rust
					color = vec3(158.0f, 67.0f, 6.0f) / 255.0f;
				}
				else
				{
					color = vec3(169.0f, 169.0f, 169.0f) / 255.0f;
				}

				createParticle(PlayerPosition.position + vec2(0.0f, Player_BB_HEIGHT * 0.9), particleVelocity, minY, color, sizeScale);
			}
		}
	}

	// animation frame selection
	for (int i = (int)registry.animations.size() - 1; i >= 0; --i)
	{
		Animation& animation = registry.animations.components[i];

		// animation upticking
		animation.elapsedTime += elapsed_ms_since_last_update;
		animation.currFrame = animation.elapsedTime / animation.totalAnimCycleTime * animation.totalFrames;


		if (animation.elapsedTime >= animation.totalAnimCycleTime)
		{
			animation.elapsedTime -= animation.totalAnimCycleTime;
		}
	}

	// changing to new animation
	Animation& playerAnim = registry.animations.get(PlayerEntity);
	RenderRequest& playerRender = registry.PlayerRenderRequests.components[0];
	if (PrevState != Player.AnimState)
	{
		if (Player.AnimState == PlayerState::WALKING)
		{
			playerAnim = RunningAnimation;
			playerRender.used_texture = TEXTURE_ASSET_ID::PlayerWalkingPast;
			
		}
		else if (Player.AnimState == PlayerState::Jumping)
		{
			playerAnim = JumpingAnimation;
			playerRender.used_texture = TEXTURE_ASSET_ID::PlayerJumpPast;
		}
		else if (Player.AnimState == PlayerState::Falling)
		{
			playerAnim = FallingAnimation;
			playerRender.used_texture = TEXTURE_ASSET_ID::PlayerFallpast;
		}
		else
		{
			playerAnim = IdleAnimation;
			playerRender.used_texture = TEXTURE_ASSET_ID::PlayerIdlePast;
		}
	}

	// changing current animation texture
	playerRender.used_texture = (TEXTURE_ASSET_ID)((int)playerAnim.baseAnimation + registry.GlobalWorldCheck.components[0].InFuture);

	ScreenState& screen = registry.screenStates.components[0];
	screen.stuckInWall = Player.stuckInWall;
	if (Player.stuckInWall)
	{
		playerAnim.elapsedTime = 0;
	}

	// shifting logic
	if (Shifting)
	{
		if (screen.CurrShiftTime_MS < screen.MaxShiftTime_MS)
		{
			// add time to shifting
			screen.CurrShiftTime_MS += elapsed_ms_since_last_update;
			//M1 interpolation implementation
			screen.shiftamount = LerpFloat(1.0f, 0.0f, screen.CurrShiftTime_MS, screen.MaxShiftTime_MS);
		}
		else
		{
			// reset shifting when time is up
			Shifting = false;
			screen.CurrShiftTime_MS = 0.0f;
			screen.shiftamount = 0.0f;
		}

	}

	handleInputBuffer();

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// level complete zoom in
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	if (LevelComplete)
	{
		assert(registry.screenStates.components.size() <= 1);

		if (screen.Curr_Vignette_Time < screen.Max_Vignette_Time)
		{
			// iris zoom effect on completing a level
			screen.Curr_Vignette_Time += elapsed_ms_since_last_update;
			registry.lightUps.components[0].LightupAmount = 1.0f;
			//M1 interpolation implementation
			screen.vignetteScale = LerpFloat(-1.5f, 1.0f, screen.Curr_Vignette_Time, screen.Max_Vignette_Time);
			screen.vignetteCenter = LerpVec3(vec3(WINDOW_WIDTH_PX / 2.0f, WINDOW_HEIGHT_PX / 2.0f, 1.0f),
				vec3(PlayerPosition.position.x + (Player_BB_HEIGHT * 0.5f), PlayerPosition.position.y + (Player_BB_HEIGHT * 0.5f), 1.0f), screen.Curr_Vignette_Time, screen.Max_Vignette_Time);
		}
		else
		{
			LevelComplete = false; // reverse the effect
			//load_map(NextMap, NextLocation);

			PlayerPosition.position = NextLocation - vec2(0, Player_BB_HEIGHT * 0.5f);
			if (PlayerMovement.velocity.y == 0.0f)
			{
				PlayerMovement.velocity.y = PLAYER_MAX_SPEED;
			}
			currMap = NextMap;
			world_level_filename = "level" + std::to_string(currMap) + ".txt";
			load_level(world_level_filename);
			
			screen.vignetteScale = 1.0f;
			screen.vignetteCenter = vec3(PlayerPosition.position.x + (Player_BB_HEIGHT * 0.5f), PlayerPosition.position.y + (Player_BB_HEIGHT * 0.5f), 1.0f);
		}
	}
	else if (screen.vignetteScale >= -2.5f)
	{
		if (screen.Curr_Vignette_Time > -2.5f)
		{
			// iris zoom effect on completing a level
			screen.Curr_Vignette_Time -= elapsed_ms_since_last_update;
			//M1 interpolation implementation
			screen.vignetteScale = LerpFloat(-1.5f, 1.0f, screen.Curr_Vignette_Time, screen.Max_Vignette_Time);
			screen.vignetteCenter = LerpVec3(vec3(WINDOW_WIDTH_PX / 2.0f, WINDOW_HEIGHT_PX / 2.0f, 1.0f),
				vec3(PlayerPosition.position.x + (Player_BB_HEIGHT * 0.5f), PlayerPosition.position.y + Player_BB_HEIGHT, 1.0f), screen.Curr_Vignette_Time, screen.Max_Vignette_Time);
		}
		else
		{
			registry.lightUps.components[0].LightupAmount = 0.0f;
			screen.vignetteScale = 0.0f;
		}
	}

	// get rid of all entities marked for deletion
	for (Entity e : EntitiesToRemove)
	{
		registry.remove_all_components_of(e);
	}

	return true;
}

// Reset the world state to its initial state
void WorldSystem::restart_game() {

	std::cout << "Restarting..." << std::endl;

	// Debugging for memory/component leaks
	registry.list_all_components();

	// Reset the game speed
	current_speed = 1.f;

	// M1: reset input buffer and frame count
	inputBuffer.clear();
	currFrame = 0;

	// Remove all entities that we created
	// All that have a motion, we could also iterate over all bug, eagles, ... but that would be more cumbersome
	while (registry.positions.entities.size() > 0)
		registry.remove_all_components_of(registry.positions.entities.back());

	// debugging for memory/component leaks
	registry.list_all_components();

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: create grid lines
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	int grid_line_width = GRID_LINE_WIDTH_PX;

	// create grid lines if they do not already exist
	if (grid_lines.size() == 0) {
		// vertical lines
		int cell_width = GRID_CELL_WIDTH_PX;
		for (int col = 0; col < 14 + 1; col++) {
			// width of 2 to make the grid easier to see
			grid_lines.push_back(createGridLine(vec2(col * cell_width, 0), vec2(grid_line_width, 2 * WINDOW_HEIGHT_PX)));
		}

		// horizontal lines
		int cell_height = GRID_CELL_HEIGHT_PX;
		for (int col = 0; col < 10 + 1; col++) {
			// width of 2 to make the grid easier to see
			grid_lines.push_back(createGridLine(vec2(0, col * cell_height), vec2(2 * WINDOW_WIDTH_PX, grid_line_width)));
		}
	}

	registry.GlobalWorldCheck.emplace(Entity());

	LevelComplete = false;
	createPlayer(renderer, { WINDOW_WIDTH_PX / 2, (WINDOW_HEIGHT_PX - (2.2 * Player_BB_HEIGHT)) / 2});
	// createPlayer(renderer, { WINDOW_WIDTH_PX / 2 - GRID_CELL_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2 - GRID_CELL_HEIGHT_PX / 2 });

	if (registry.selectables.size() == 0) {
		// TODO A2: create the selectable tiles for the tile-selector screen
		CreateSelectableTile(vec2(0.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(1.0f, 0.2f, 0.2f), SELECT_TILE_ID::BASE_TILE);
		CreateSelectableTile(vec2(1.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(0.0f, 0.2f, 1.0f), SELECT_TILE_ID::MOVING_TILE);
		CreateSelectableTile(vec2(2.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(0.0f, 0.8f, 0.8f), SELECT_TILE_ID::END_TILE);
	}

	// creating tile map
	//load_map(currMap, NextLocation);

	registry.positions.get(registry.players.entities[0]).position = NextLocation - vec2(0, Player_BB_HEIGHT * 0.5f);
	if (registry.movements.get(registry.players.entities[0]).velocity.y == 0.0f)
	{
		registry.movements.get(registry.players.entities[0]).velocity.y = PLAYER_MAX_SPEED;
	} 
	world_level_filename = "level" + std::to_string(currMap) + ".txt";
	load_level(world_level_filename);

	registry.screenStates.components[0].vignetteScale = 0.0f;
}

// Compute collisions between entities
void WorldSystem::handle_collisions(float elapsed_ms) {
	std::vector<Entity> EntitiesToRemove = {};
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: Loop over all collisions detected by the physics system
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	float step_seconds = elapsed_ms / 1000.f;
	// reset collision state
	for (auto& colState : registry.collisionStates.entities) {
		CollisionState& collisionStateComponent = registry.collisionStates.get(colState);
		collisionStateComponent.left = false;
		collisionStateComponent.right = false;
		collisionStateComponent.top = false;
		collisionStateComponent.bot = false;
	}

	ComponentContainer<Collision>& collision_container = registry.collisions;
	// boundary box scale
	float bb_scale = 0.43f;
	vec2 collisionThreshHold = vec2(GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX) * 0.1f;
	// loop over all collisions
	for (uint i = 0; i < collision_container.components.size(); i++) {
		const Entity& e = collision_container.entities[i];
		Collision& c = collision_container.get(e);
		const Entity& other = c.other;

		if (registry.GlobalWorldCheck.components[0].InFuture == registry.FutureWorldElements.has(e) || registry.movements.has(e)) {
			if (registry.movements.has(e))
			{
				//std::cout << "checking player ai collision" << std::endl;
			}
			Movement& movement = registry.movements.get(other);
			vec2 MaxMoved = vec2(movement.velocity.x * step_seconds, std::max(movement.velocity.y * step_seconds, GRID_CELL_HEIGHT_PX * 0.2f) * (movement.velocity.y >= 0.0f ? 1 : -1));
			/*std::cout << MaxMoved.x << " " << MaxMoved.y << std::endl;*/
			if (!registry.exitTiles.has(e)) {
				CollisionState& collisionState = registry.collisionStates.get(other);
				Position& motionPosition = registry.positions.get(other);
				AABBCollider& motionEntityCollider = registry.aabbColliders.get(other);
				vec2 MovementEntityCalculatedPosition = motionEntityCollider.position + motionEntityCollider.positionOffset;
				AABBCollider& tilePosition = registry.aabbColliders.get(e);
				bool bShouldMoveUp = false;
				bool bShouldMoveDown = false;
				bool bShouldMoveLeft = false;
				bool bShouldMoveRight = false;

				// logic parameters
				vec2 MaxMovementEntityBounds = MovementEntityCalculatedPosition + motionEntityCollider.scale * bb_scale;
				vec2 MinMovementEntityBounds = MovementEntityCalculatedPosition - motionEntityCollider.scale * bb_scale;
				vec2 MaxTileEntityBounds = tilePosition.position + tilePosition.scale * bb_scale;
				vec2 MinTileEntityBounds = tilePosition.position - tilePosition.scale * bb_scale;

				// obstacle on bottom
				if ((int)MovementEntityCalculatedPosition.y < (int)tilePosition.position.y &&
					MinMovementEntityBounds.x < MaxTileEntityBounds.x &&
					MaxMovementEntityBounds.x > MinTileEntityBounds.x) {
					
					// pushing out of box code
					if ((tilePosition.position.y - MovementEntityCalculatedPosition.y) >= tilePosition.scale.y * 0.4f || movement.velocity.y > PLAYER_MAX_SPEED)
					{
						bShouldMoveUp = true;
					}
					// falling
					if (movement.velocity.y > 0.0f)
					{
						if (registry.players.has(other))
						{
							registry.players.components[0].prevFallingVelocity = movement.velocity.y;
							registry.players.components[0].wasFalling = true;
						}
						movement.velocity.y = 0.0f;
					}
					collisionState.bot = true;

					if (registry.players.has(other)) {
						registry.players.get(other).isOnGround = true;
					}
				}
				// obstacle on top
				if ((int)MovementEntityCalculatedPosition.y > (int)tilePosition.position.y &&
					MinMovementEntityBounds.x < MaxTileEntityBounds.x &&
					MaxMovementEntityBounds.x > MinTileEntityBounds.x) {
					if (movement.velocity.y < 0.0f) {
						movement.velocity.y = 0.0f;
					}
					// pushing out of box code
					if ((MovementEntityCalculatedPosition.y - tilePosition.position.y) >= tilePosition.scale.y * 0.4f)
					{
						bShouldMoveDown = true;
					}
					collisionState.top = true;
				}
				if (bShouldMoveUp && !collisionState.top)
				{
					motionPosition.position.y = tilePosition.position.y - abs((1.f + motionEntityCollider.positionOffset.y / motionEntityCollider.scale.y) * tilePosition.scale.y);	
				}
				if (bShouldMoveDown && !collisionState.bot)
				{
					motionPosition.position.y = tilePosition.position.y + abs((motionEntityCollider.positionOffset.y / motionEntityCollider.scale.y) * tilePosition.scale.y);
				}
				MovementEntityCalculatedPosition = motionPosition.position + motionEntityCollider.positionOffset;
				MaxMovementEntityBounds = MovementEntityCalculatedPosition + motionEntityCollider.scale * bb_scale;
				MinMovementEntityBounds = MovementEntityCalculatedPosition - motionEntityCollider.scale * bb_scale;
				MaxTileEntityBounds = tilePosition.position + tilePosition.scale * bb_scale;
				MinTileEntityBounds = tilePosition.position - tilePosition.scale * bb_scale;
				// obstacle on left
				if ((int)MovementEntityCalculatedPosition.x > (int)tilePosition.position.x &&
					MaxMovementEntityBounds.y > MinTileEntityBounds.y &&
					MinMovementEntityBounds.y < MaxTileEntityBounds.y) {
					if (movement.velocity.x < 0.0f)
					{
						movement.velocity.x = 0.0f;
					}
					// pushing out of box code
					if ((MovementEntityCalculatedPosition.x - tilePosition.position.x) >= tilePosition.scale.x * 0.6f)
					{
						bShouldMoveRight = true;
					}
					else 
					{
						collisionState.left = true;
					}
				}
				// obstacle on right
				if ((int) MovementEntityCalculatedPosition.x < (int) tilePosition.position.x &&
					MaxMovementEntityBounds.y > MinTileEntityBounds.y &&
					MinMovementEntityBounds.y < MaxTileEntityBounds.y) {
					if (movement.velocity.x > 0.0f)
					{
						movement.velocity.x = 0.0f;
					}
					// pushing out of box code
					if ((tilePosition.position.x - MovementEntityCalculatedPosition.x) >= tilePosition.scale.x * 0.6f)
					{
						bShouldMoveLeft = true;
					}
					else 
					{
						collisionState.right = true;
					}
				}
				if (bShouldMoveRight && !collisionState.right)
				{
					motionPosition.position.x = tilePosition.position.x + abs((1.f + motionEntityCollider.positionOffset.x / motionEntityCollider.scale.x) * tilePosition.scale.x);
				}
				if (bShouldMoveLeft && !collisionState.left)
				{
					motionPosition.position.x = tilePosition.position.x - abs((1.f + motionEntityCollider.positionOffset.x / motionEntityCollider.scale.x) * tilePosition.scale.x);
				}
				MovementEntityCalculatedPosition = motionPosition.position + motionEntityCollider.positionOffset;

				// inside obstacle
				if (MovementEntityCalculatedPosition.x - (abs(motionEntityCollider.scale.x) * bb_scale) < tilePosition.position.x + (abs(tilePosition.scale.x) * bb_scale) &&
					MovementEntityCalculatedPosition.x + (abs(motionEntityCollider.scale.x) * bb_scale) > tilePosition.position.x - (abs(tilePosition.scale.x) * bb_scale) &&
					MovementEntityCalculatedPosition.y + (abs(motionEntityCollider.scale.y) * bb_scale) >= tilePosition.position.y - (abs(tilePosition.scale.y) * bb_scale) &&
					MovementEntityCalculatedPosition.y - (abs(motionEntityCollider.scale.y) * bb_scale) <= tilePosition.position.y + (abs(tilePosition.scale.y) * bb_scale)) {
					movement.velocity.x = 0.0f;
					collisionState.left = true;
					collisionState.right = true;
				}

				//// resolving stuck in wall collision (bottom)
				//if ((!collisionState.top && collisionState.left && collisionState.right && collisionState.bot && (bWasFalling || (tilePosition.position.y - MovementEntityCalculatedPosition.y) > tilePosition.scale.y * 0.35f))
				//	|| (registry.movingPlatforms.has(e) && MovementEntityCalculatedPosition.y < tilePosition.position.y && !collisionState.left && !collisionState.right))
				//{
				//	motionPosition.position.y = tilePosition.position.y - abs((1.f + motionEntityCollider.positionOffset.y / motionEntityCollider.scale.y) * tilePosition.scale.y);
				//}
				//std::cout << MovementEntityCalculatedPosition.x << " " << MovementEntityCalculatedPosition.y << std::endl;
			}
			else {
				// can only apply to player
				Position& playerPosition = registry.positions.get(other);
				AABBCollider& tilePosition = registry.aabbColliders.get(e);
				AABBCollider& playerColliderPosition = registry.aabbColliders.get(other);
				vec2 PlayerCalculatedPosition = playerColliderPosition.position + playerColliderPosition.positionOffset;

				// path on right side of map
				if (tilePosition.position.x > WINDOW_WIDTH_PX * 0.95 &&
					movement.velocity.x > 0 &&
					PlayerCalculatedPosition.x > WINDOW_WIDTH_PX - GRID_CELL_WIDTH_PX * 0.25) {
					LevelComplete = true;
				}
				// path on left side of map
				else if (tilePosition.position.x < WINDOW_WIDTH_PX * 0.1 &&
					movement.velocity.x < 0 &&
					PlayerCalculatedPosition.x < GRID_CELL_WIDTH_PX * 0.25) {
					LevelComplete = true;
				}
				// path on bottom side of map
				else if (tilePosition.position.y < WINDOW_HEIGHT_PX * 0.1 &&
					movement.velocity.y < 0 &&
					PlayerCalculatedPosition.y < GRID_CELL_HEIGHT_PX * 0.25) {
					LevelComplete = true;
				}
				// path on top side of map
				else if (tilePosition.position.y > WINDOW_HEIGHT_PX * 0.9 &&
					movement.velocity.y > 0 &&
					PlayerCalculatedPosition.y > GRID_CELL_HEIGHT_PX - WINDOW_HEIGHT_PX * 0.25) {
					LevelComplete = true;
				}

				if (LevelComplete)
				{
					ExitTile& exit = registry.exitTiles.get(e);
					NextMap = exit.MoveToNextMap;
					NextLocation = exit.outPos;
				}
			}
		}

		// perhaps unnecessary to check same pair of collisions
		// 
		//if (registry.tiles.has(other) && registry.players.has(e) &&
		//	// check if tileset matches timeline
		//	registry.GlobalWorldCheck.components[0].InFuture == registry.FutureWorldElements.has(other)) {
		//	Movement& movement = registry.movements.get(e);
		//	if (registry.tiles.get(other).MoveToNextMap == -1) {
		//		CollisionState& collisionState = registry.collisionStates.get(e);
		//		Position& playerPosition = registry.positions.get(e);
		//		Position& tilePosition = registry.positions.get(other);

		//		// obstacle on bottom
		//		if (PlayerCalculatedPosition.y < tilePosition.position.y &&
		//			playerPosition.position.x - abs(playerPosition.scale.x / bb_scale) < tilePosition.position.x + abs(tilePosition.scale.x / bb_scale) &&
		//			playerPosition.position.x + abs(playerPosition.scale.x / bb_scale) > tilePosition.position.x - abs(tilePosition.scale.x / bb_scale)) {
		//			// falling
		//			if (movement.velocity.y > 0) {
		//				movement.velocity.y = 0;
		//			}
		//			collisionState.bot = true;
		//			registry.players.get(e).isOnGround = true;
		//			playerPosition.position.y = tilePosition.position.y - abs(tilePosition.scale.y);
		//		}
		//		// obstacle on left
		//		if (playerPosition.position.x > tilePosition.position.x &&
		//			playerPosition.position.y >= tilePosition.position.y - tilePosition.scale.y / 2 &&
		//			playerPosition.position.y <= tilePosition.position.y + tilePosition.scale.y / 2) {
		//			movement.velocity.x = 0;
		//			collisionState.left = true;
		//		}
		//		// obstacle on right
		//		if (playerPosition.position.x < tilePosition.position.x &&
		//			playerPosition.position.y >= tilePosition.position.y - tilePosition.scale.y / 2 &&
		//			playerPosition.position.y <= tilePosition.position.y + tilePosition.scale.y / 2) {
		//			movement.velocity.x = 0;
		//			collisionState.right = true;
		//		}
		//		// obstacle on top
		//		if (playerPosition.position.y > tilePosition.position.y &&
		//			playerPosition.position.x - abs(playerPosition.scale.x / bb_scale) < tilePosition.position.x + abs(tilePosition.scale.x / bb_scale) &&
		//			playerPosition.position.x + abs(playerPosition.scale.x / bb_scale) > tilePosition.position.x - abs(tilePosition.scale.x / bb_scale)) {
		//			if (movement.velocity.y < 0) {
		//				movement.velocity.y = 0;
		//			}
		//			collisionState.top = true;
		//		}
		//	}
		//	else {
		//		Position& tilePosition = registry.positions.get(other);

		//		// path on right side of map
		//		if (tilePosition.position.x > WINDOW_WIDTH_PX * 0.95 &&
		//			movement.velocity.x > 0) {
		//			LevelComplete = true;
		//			NextMap = (registry.tiles.get(other).MoveToNextMap);
		//		}
		//		// path on left side of map
		//		else if (tilePosition.position.x < WINDOW_WIDTH_PX * 0.1 &&
		//			movement.velocity.x < 0) {
		//			LevelComplete = true;
		//			NextMap = (registry.tiles.get(other).MoveToNextMap);
		//		}
		//		// path on bottom side of map
		//		else if (tilePosition.position.y < WINDOW_HEIGHT_PX * 0.1 &&
		//			movement.velocity.y < 0) {
		//			LevelComplete = true;
		//			NextMap = (registry.tiles.get(other).MoveToNextMap);
		//		}
		//		// path on top side of map
		//		else if (tilePosition.position.y > WINDOW_HEIGHT_PX * 0.9 &&
		//			movement.velocity.y > 0) {
		//			LevelComplete = true;
		//			NextMap = (registry.tiles.get(other).MoveToNextMap);
		//		}
		//	}
		//}
	}

	// get rid of all entities marked for deletion
	for (Entity e : EntitiesToRemove)
	{
		registry.remove_all_components_of(e);
	}

	// Remove all collisions from this simulation step
	registry.collisions.clear();
}

// Should the game be over ?
bool WorldSystem::is_over() const {
	return bool(glfwWindowShouldClose(window));
}

bool WorldSystem::save_level(const std::string& filename) {

	std::cout << "Saving level file: " << filename << std::endl;

	// TODO: save the non-selectable tiles using the correct format for loading
	std::string fullFile = LevelFullPath + filename;

	std::ofstream SaveFile(fullFile);

	// Write to the file
	auto& Tiles = registry.tiles;
	for (int i = 0; i < Tiles.components.size(); i++)
	{
		Entity& e = Tiles.entities[i];
		Tile& t = registry.tiles.get(e);
		
		if (!registry.selectables.has(e) && t.Collidable)
		{
			Position& p = registry.positions.get(e);
			bool isInFuture = false;
			int ExitWorld = -1;
			vec2 ExitPosition = vec2(0,0);
			if (registry.FutureWorldElements.has(e))
			{
				isInFuture = true;
			}
			if (registry.exitTiles.has(e))
			{
				ExitPosition = registry.exitTiles.get(e).outPos;
				ExitWorld = registry.exitTiles.get(e).MoveToNextMap;
			}
			SaveFile << "tile " << (int)(p.position.x / GRID_CELL_WIDTH_PX) << " " << (int) (p.position.y / GRID_CELL_HEIGHT_PX) << " " //tile position
				<< ExitWorld << " " << (int)(ExitPosition.x / GRID_CELL_WIDTH_PX) << " " << (int)(ExitPosition.y / GRID_CELL_HEIGHT_PX) << " " // if it is world transition tile
				<< (int)t.isMoving << " " << (int)(t.startPos.x / GRID_CELL_HEIGHT_PX) << " " << (int)(t.startPos.y / GRID_CELL_HEIGHT_PX) << " " << 
				(int)(t.endPos.x / GRID_CELL_HEIGHT_PX) << " " << (int)(t.endPos.y / GRID_CELL_HEIGHT_PX) << " " << (int)isInFuture << "\n"; // if it is moving tile
		}
	}

	// Close the file
	SaveFile.close();
	return true;
}

bool WorldSystem::load_level(const std::string& filename) {
	for (Entity e : registry.tiles.entities)
	{
		registry.remove_all_components_of(e);
	}
	for (auto& cart : registry.carts.entities) {
		registry.remove_all_components_of(cart);
	}

	std::cout << "Loading level file: " << filename << std::endl;
	// TODO: clear the current (non-selectable) tile Entities
	// TODO: open the file, read each line, and create a level tile
	// FORMAT: tile <tile-x> <tile-y> <TEXTURE_ASSET_ID>

	std::string fullFile = LevelFullPath + filename;
	std::ifstream level_file(fullFile);

	if (level_file.is_open())
	{
		std::string line;

		std::string tile;
		int tile_x;
		int tile_y;
		int NextMap;
		int exit_x;
		int exit_y;
		bool moving;
		int move_start_x;
		int move_start_y;
		int move_end_x;
		int move_end_y;
		bool inFuture;

		while (!level_file.eof())
		{
			std::getline(level_file, line);

			//reset
			tile = "";
			tile_x = 0;
			tile_y = 0;
			NextMap = -1;
			exit_x = 0;
			exit_y = 0;
			moving = 0;
			move_start_x = 0;
			move_start_y = 0;
			move_end_x = 0;
			move_end_y = 0;
			inFuture = 0;

			if (line.length() > 0)
			{
				std::stringstream ss_line(line);
				ss_line >> tile >> tile_x >> tile_y >> NextMap >> exit_x >> exit_y >> moving >> move_start_x >> move_start_y >> move_end_x >> move_end_y >> inFuture;
				//ss_line >> tile >> tile_x >> tile_y >> NextMap >> exit_x >> exit_y >> moving >> inFuture;
				//std::cout << "tile x: " << tile_x << "     tile y: " << tile_y << "     tile texture: " << tile_texture << std::endl;
				//CreateTile(vec2(tile_x, tile_y), vec2(exit_x, exit_y), vec2(), vec2(), NextMap, inFuture, NextMap, moving);
				CreateTile(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX),
					vec2((exit_x + 0.5f) * GRID_CELL_WIDTH_PX, (exit_y + 0.5f) * GRID_CELL_HEIGHT_PX),
					vec2((move_start_x + 0.5f) * GRID_CELL_WIDTH_PX, (move_start_y + 0.5f) * GRID_CELL_HEIGHT_PX),
					vec2((move_end_x + 0.5f) * GRID_CELL_WIDTH_PX, (move_end_y + 0.5f) * GRID_CELL_HEIGHT_PX), true, inFuture, NextMap, moving);
			}
		}
		level_file.close();

		// hardcoded cart:
		if (filename == "level12.txt") {
			CreateCart(vec2((3 + 0.5f) * GRID_CELL_WIDTH_PX, (2 + 0.5f) * GRID_CELL_HEIGHT_PX));
			CreateCart(vec2((5 + 0.5f) * GRID_CELL_WIDTH_PX, (7 + 0.5f) * GRID_CELL_HEIGHT_PX));
		}
		return true;
	}
	return false;
}

// on key callback
void WorldSystem::on_key(int key, int, int action, int mod) {

	// exit game w/ ESC
	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE) {
		close_window();
	}

	// Resetting game
	if (action == GLFW_RELEASE && key == GLFW_KEY_R) {
		int w, h;
		glfwGetWindowSize(window, &w, &h);

		restart_game();
	}
	/*if (action == GLFW_RELEASE && key == GLFW_KEY_E) {
		LevelComplete = !LevelComplete;
	}*/
	// referencing player
	Player& Player = registry.players.components[0];
	Entity& PlayerEntity = registry.players.entities[0];
	Movement& PlayerMotion = registry.movements.get(PlayerEntity);
	Position& PlayerPosition = registry.positions.get(PlayerEntity);

	if (action == GLFW_PRESS && (key == GLFW_KEY_A || key == GLFW_KEY_LEFT || key == GLFW_KEY_D || key == GLFW_KEY_RIGHT))
	{
		inputBuffer[key] = true;

	}

	if (key == GLFW_KEY_LEFT_SHIFT)
	{
		if (action == GLFW_PRESS) {
			inputBuffer[key] = true;
		}
		if (action == GLFW_RELEASE) {
			inputBufferFrameTracker[key] = currFrame;
		}
	}

	if (action == GLFW_RELEASE && (key == GLFW_KEY_D || key == GLFW_KEY_RIGHT || key == GLFW_KEY_A || key == GLFW_KEY_LEFT))
	{
		// only set velocity to 0 if both left and right buttons aren't being pressed
		inputBuffer[key] = false;
		if (!inputBuffer[GLFW_KEY_D] && !inputBuffer[GLFW_KEY_A] && !inputBuffer[GLFW_KEY_RIGHT] && !inputBuffer[GLFW_KEY_LEFT]) {
			PlayerMotion.velocity.x = 0.0f;
		}

	}

	// M1: jump with space/w/up
	if (key == GLFW_KEY_SPACE || key == GLFW_KEY_W || key == GLFW_KEY_UP && !Player.stuckInWall) {
		if (action == GLFW_PRESS) {
			inputBuffer[key] = true;
		}
		if (action == GLFW_RELEASE) {
			inputBufferFrameTracker[key] = currFrame;
		}

	}

	// A2: P - switch to playing mode
	if (key == GLFW_KEY_P) {
		if (action == GLFW_RELEASE) {

			// toggle between playing and drawing modes
			if (game_screen == GAME_SCREEN_ID::TILE_SELECTOR) {
				game_screen = GAME_SCREEN_ID::PLAYING;
				std::cout << "playing screen" << std::endl;
			}
			else if (game_screen == GAME_SCREEN_ID::PLAYING) {
				game_screen = GAME_SCREEN_ID::TILE_SELECTOR;
				std::cout << "level drawing screen" << std::endl;
			}
		}
	}

	if (key == GLFW_KEY_K) {
		if (action == GLFW_RELEASE) {
			if (save_level(world_level_filename)) {
				std::cout << "INFO: level saved to: " << world_level_filename << std::endl;
			}
			else {
				std::cout << "ERROR: failed to save level: " << world_level_filename << std::endl;
			}
		}
	}

	// A2: L - load level map
	if (key == GLFW_KEY_L) {
		if (action == GLFW_RELEASE) {
			if (load_level(world_level_filename)) {
				std::cout << "INFO: level loaded: " << world_level_filename << std::endl;
			}
			else {
				std::cout << "ERROR: failed to load level: " << world_level_filename << std::endl;
			}
		}
	}

	if (key == GLFW_KEY_PAGE_UP && action == GLFW_RELEASE)
	{
		currMap++;
		registry.positions.get(registry.players.entities[0]).position = vec2(0,0);
		world_level_filename = "level" + std::to_string(currMap) + ".txt";
		load_level(world_level_filename);
	}

	if (key == GLFW_KEY_PAGE_DOWN && action == GLFW_RELEASE)
	{
		if (currMap > 0)
		{
			currMap--;
			registry.positions.get(registry.players.entities[0]).position = vec2(0, 0);
			world_level_filename = "level" + std::to_string(currMap) + ".txt";
			load_level(world_level_filename);
		}
	}

	if (SelectingNextWorld)
	{
		if (key == GLFW_KEY_PERIOD && action == GLFW_RELEASE)
		{
			NextTileWorld++;
		}
		else if (key == GLFW_KEY_COMMA && action == GLFW_RELEASE)
		{
			if (NextTileWorld > 0)
			{
				NextTileWorld--;
			}
		}
		else if (key == GLFW_KEY_ENTER && action == GLFW_RELEASE)
		{
			bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;
			CreateTile(FirstTilePos, SecondTilePos, vec2(), vec2(), true, CurrentlyInFuture, NextTileWorld, false);
			SelectingNextWorld = false;
			SelectedTile = SELECT_TILE_ID::TILE_COUNT;
		}
	}
}

void WorldSystem::handleInputBuffer() {
	Player& Player = registry.players.components[0];
	Entity& PlayerEntity = registry.players.entities[0];
	Movement& PlayerMotion = registry.movements.get(PlayerEntity);
	Position& PlayerPosition = registry.positions.get(PlayerEntity);
	CollisionState& CollisionState = registry.collisionStates.get(PlayerEntity);

	// reset input buffer based on how many frames have passed
	for (auto& iterator = inputBufferFrameTracker.begin(); iterator != inputBufferFrameTracker.end(); ) {
		auto& key = iterator->first;
		auto& frameCount = iterator->second;
		// reset input buffer after n frames have passed
		if ((currFrame - frameCount) > inputBufferFrameLimit) {
			inputBuffer[key] = false;
			iterator = inputBufferFrameTracker.erase(iterator);
			continue;
		}
		++iterator;
	}

	// handle key presses in input buffer
	for (auto& pair : inputBuffer) {
		auto& key = pair.first;
		auto& state = pair.second;
		// jump
		if (state
			&& (key == GLFW_KEY_SPACE || key == GLFW_KEY_W || key == GLFW_KEY_UP)
			&& CollisionState.bot && !CollisionState.top && !Player.stuckInWall) {
			PlayerMotion.velocity.y = JUMP_STRENGTH;
			bShouldJump = true;
			Player.isOnGround = false;
			CollisionState.bot = false;
			inputBuffer[key] = false;
		}
		// world shift
		if (state && key == GLFW_KEY_LEFT_SHIFT && !Shifting) {
			registry.GlobalWorldCheck.components[0].InFuture = !registry.GlobalWorldCheck.components[0].InFuture;
			Shifting = true;
			inputBuffer[key] = false;
		}

	}

	// player goes right
	// player is pressing D or Right arrow key
	if ((!inputBuffer[GLFW_KEY_A] && !inputBuffer[GLFW_KEY_LEFT]) && (inputBuffer[GLFW_KEY_D] || inputBuffer[GLFW_KEY_RIGHT])
		&& !CollisionState.right) {
		Player.dir = 1;
		PlayerMotion.velocity.x = Player.maxSpeed * Player.dir;
		PlayerPosition.scale.x = std::abs(PlayerPosition.scale.x) * -1;
	}
	// player goes left
	// player is pressing A or Left arrow key
	if ((inputBuffer[GLFW_KEY_A] || inputBuffer[GLFW_KEY_LEFT]) && (!inputBuffer[GLFW_KEY_D]) && !inputBuffer[GLFW_KEY_RIGHT] &&
		!CollisionState.left) {
		Player.dir = -1;
		PlayerMotion.velocity.x = Player.maxSpeed * Player.dir;
		PlayerPosition.scale.x = std::abs(PlayerPosition.scale.x);
	}
}

void WorldSystem::on_mouse_move(vec2 mouse_position) {

	// record the current mouse position
	mouse_pos_x = mouse_position.x;
	mouse_pos_y = mouse_position.y;
}

void WorldSystem::on_mouse_button_pressed(int button, int action, int mods) {

	if (action == GLFW_PRESS) {

		int tile_x = (int)(mouse_pos_x / GRID_CELL_WIDTH_PX);
		int tile_y = (int)(mouse_pos_y / GRID_CELL_HEIGHT_PX);

		std::cout << "mouse position: " << mouse_pos_x << ", " << mouse_pos_y << std::endl;
		std::cout << "mouse tile position: " << tile_x << ", " << tile_y << std::endl;

		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		// TODO A1: place invaders on the left, except top left spot
		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		// TODO A1: place a tower on the right, except top right spot
		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

			// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
			// TODO A1: right-click removes towers
			// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

			// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
			// TODO A1: left-click adds new tower (removing any existing towers), up to max_towers
			// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

		bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;
		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		// TODO A2: left-click adds a tile (or cycles to next tile if already occupied)
		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		if (button == GLFW_MOUSE_BUTTON_LEFT) {

			// TODO: calculate the tile location based on the mouse location

			// TODO: on the drawing screen (not row 0):
			// - remove any existing tile at the location
			// - create a new level tile using the currently selected drawing_tile
			//
			if (game_screen == GAME_SCREEN_ID::PLAYING && SelectedTile != (SELECT_TILE_ID)select_count)
			{
				if (!placingSecondTile)
				{
					std::cout << "spawnnig" << std::endl;
					if (SelectedTile == (SELECT_TILE_ID::BASE_TILE))
					{
						CreateTile(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX), vec2(0, 0), vec2(0, 0), vec2(0, 0), true, CurrentlyInFuture, -1, false);
					}
					else if (SelectedTile == (SELECT_TILE_ID::MOVING_TILE) || SelectedTile == SELECT_TILE_ID::END_TILE)
					{
						placingSecondTile = true;
						FirstTilePos = vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX);
					}
				}
				else
				{
					if(SelectedTile == (SELECT_TILE_ID::MOVING_TILE))
					{
						placingSecondTile = false;
						SelectedTile = (SELECT_TILE_ID)select_count;
						CreateTile(FirstTilePos, vec2(0, 0), FirstTilePos, vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX), true, CurrentlyInFuture, -1, true);
					} 
					else if (SelectedTile == SELECT_TILE_ID::END_TILE)
					{
						NextTileWorld = currMap;
						SelectingNextWorld = true;
						placingSecondTile = false;
						SecondTilePos = vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX);
					}
				}
			}

			// TODO: on the tile-selector screen:
			// - set the selected tile as the drawing_tile
			else if (game_screen == GAME_SCREEN_ID::TILE_SELECTOR)
			{
				auto& SelectableTiles = registry.selectables;
				for (int i = 0; i < SelectableTiles.components.size(); i++)
				{
					Entity& e = SelectableTiles.entities[i];
					Position& p = registry.positions.get(e);
					Selectable& s = registry.selectables.get(e);
					if (p.position == vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX))
					{
						SelectedTile = s.tile_id;
						std::cout << (int)SelectedTile << std::endl;
					}
				}
			}
		}

		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		// TODO A2: right-click (or shift+left-click) removes a tile
		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		if (button == GLFW_MOUSE_BUTTON_RIGHT) {

			// TODO: calc tile coordinates

			// TODO: on the drawing screen, remove any tiles at the clicked location

			if (game_screen == GAME_SCREEN_ID::PLAYING)
			{
				auto& Tiles = registry.tiles;
				for (int i = 0; i < Tiles.components.size(); i++)
				{
					Entity& e = Tiles.entities[i];
					Tile& t = registry.tiles.get(e);
					if (registry.positions.has(e))
					{
						Position& p = registry.positions.get(e);

						if (!registry.selectables.has(e) && vec2((int) p.position.x / GRID_CELL_WIDTH_PX, (int)p.position.y / GRID_CELL_HEIGHT_PX) == vec2((tile_x), (tile_y)))
						{
							std::cout << "removing" << std::endl;
							registry.remove_all_components_of(e);
						}
					}
				}
			}
		}
	}
}