// Header
#include "world_system.hpp"
#include "world_init.hpp"

// stlib
#include <cassert>
#include <sstream>
#include <iostream>
#include <string>
#include <filesystem>
namespace fs = std::filesystem;

#include "physics_system.hpp"
#include <sound_system.hpp>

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
	SoundSystem::getInstance().cleanup();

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
	window = glfwCreateWindow(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX, "Chronoshift: ", nullptr, nullptr);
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

	// initialize SDL
	if (!SoundSystem::getInstance().init()) {
		return false;
	}

	std::cout << "Initialized SDL audio system" << std::endl;

	// load all sounds and music
	bool walking = SoundSystem::getInstance().loadSoundEffect("walking", "walking.wav");
	bool stuck = SoundSystem::getInstance().loadSoundEffect("stuck", "stuck.wav");
	bool shifting_to_past = SoundSystem::getInstance().loadSoundEffect("shifting_to_past", "shifting_to_past.wav");
	bool shifting_to_future = SoundSystem::getInstance().loadSoundEffect("shifting_to_future", "shifting_to_future.wav");
	bool jumping = SoundSystem::getInstance().loadSoundEffect("jumping", "jumping.wav");
	bool thud = SoundSystem::getInstance().loadSoundEffect("thud", "thud.wav");
	bool level_transition = SoundSystem::getInstance().loadSoundEffect("level_transition", "level_transition.wav");
	bool mouse_click_1 = SoundSystem::getInstance().loadSoundEffect("mouse_click_1", "mouse_click_1.wav");
	bool mouse_click_2 = SoundSystem::getInstance().loadSoundEffect("mouse_click_2", "mouse_click_2.wav");
	bool background_music = SoundSystem::getInstance().loadMusic("background_music", "background_music.wav");

	// check if all sounds loaded properly
	if (!walking || !stuck || !shifting_to_past || !shifting_to_future || !jumping || !level_transition  || 
		!mouse_click_1 || !mouse_click_2 || !background_music)
	{
		return false;
	}

	std::cout << "Loaded all sounds and music successfully" << std::endl;

	SoundSystem::getInstance().setMusicVolume(MAX_VOLUME / 2);

	return true;
}

void WorldSystem::init(RenderSystem* renderer_arg) {

	this->renderer = renderer_arg;

	// Set all states to default
	restart_game();

	// start playing background music indefinitely
	std::cout << "Starting music..." << std::endl;
	SoundSystem::getInstance().playMusic("background_music");

	// create UI
	createMainMenuScreen();
	createLevelSelectorScreen();
	createPauseMenuScreen();
	CreatePauseButton();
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
		/*title_ss << "Level: " << currMap << " Collision State: " << state.top << ", " << state.bot << ", " << state.left << ", " << state.right
			<< "   In Future World: " << registry.GlobalWorldCheck.components[0].InFuture << "   FPS: " << (int)(1000.0f / elapsed_ms_since_last_update);*/
		title_ss << "Chronoshift|FPS: " << (int)(1000.0f / elapsed_ms_since_last_update);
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

	// flag to track if stuck sfx has been played
	static bool stuck_in_wall_sfx_played = false;

	if (state.left && state.right)
	{
		Player.stuckInWall = true;
		PlayerMovement.velocity = vec2();

		// only play stuck sfx it it hasn't been played already
		if (!stuck_in_wall_sfx_played)
		{
			SoundSystem::getInstance().playSoundEffect("stuck", 0);
			stuck_in_wall_sfx_played = true;
		}
	}
	else if (!bEndingAnimation)
	{
		Player.stuckInWall = false;
		stuck_in_wall_sfx_played = false;
		SoundSystem::getInstance().stopSoundEffect("stuck");
	}
	bPreviouslyOnGround = state.bot;

	// checking if player is falling
	if (state.bot && !Player.stuckInWall)
	{
		coyoteTime = 0.0f;
		Player.isOnGround = true;
	}
	else
	{
		coyoteTime += elapsed_ms_since_last_update;
		Player.isOnGround = false;
	}

	vec2 DistTraveled = PlayerPosition.position - lastPosition;
	float maxDistance = PLAYER_MAX_SPEED * 0.5f * elapsed_ms_since_last_update * 0.001;

	if (game_screen == GAME_SCREEN_ID::PLAYING && DistTraveled.x * DistTraveled.x + DistTraveled.y * DistTraveled.y	< maxDistance * maxDistance && currMap < 22 && !bEndingAnimation)
	{
		TimeSinceLastMajorMovement += elapsed_ms_since_last_update;
	}
	else
	{
		TimeSinceLastMajorMovement = 0.0f;
	}
	lastPosition = PlayerPosition.position;

	// checkign if reminder needs to be set
	if (TimeSinceLastMajorMovement >= Time_To_Remind && currMap < 22 && !bEndingAnimation)
	{
		renderer->bShouldRenderRemind = true;
	}
	else
	{
		renderer->bShouldRenderRemind = false;
	}

	// states for animations
	PlayerState PrevState = Player.AnimState;
	bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;

	if (Player.isOnGround == false)
	{
		if (bShouldJump)
		{
			SoundSystem::getInstance().playSoundEffect("jumping", 0);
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

		// only play the walking sfx if it isn't already playing
		if (!SoundSystem::getInstance().isSoundEffectPlaying("walking"))
		{
			SoundSystem::getInstance().playSoundEffect("walking", 0);
		}

		// only play the walking sfx if it isn't already playing
		if (!SoundSystem::getInstance().isSoundEffectPlaying("walking"))
		{
			SoundSystem::getInstance().playSoundEffect("walking", 0);
		}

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
		SoundSystem::getInstance().stopSoundEffect("walking");
	}
	time_since_last_particle -= elapsed_ms_since_last_update;

	// spawn particles on fall
	if (Player.wasFalling)
	{
		SoundSystem::getInstance().playSoundEffect("thud", 0);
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
		// tutorial dissapearing logic
		bWorldShifted = true;
		if (!Player.stuckInWall)
		{
			bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;
			if (CurrentlyInFuture) {
				SoundSystem::getInstance().stopSoundEffect("shifting_to_past");

				if (!SoundSystem::getInstance().isSoundEffectPlaying("shifting_to_future"))
				{
					SoundSystem::getInstance().playSoundEffect("shifting_to_future");
				}
			}
			else
			{
				SoundSystem::getInstance().stopSoundEffect("shifting_to_future");

				if (!SoundSystem::getInstance().isSoundEffectPlaying("shifting_to_past"))
				{
					SoundSystem::getInstance().playSoundEffect("shifting_to_past");
				}
			}
		}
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
	else 
	{
		SoundSystem::getInstance().stopSoundEffect("shifting");
	}


	// tutorial dissapearing logic
	if (currMap == 0 && std::abs(PlayerPosition.position.x - NextLocation.x) > GRID_CELL_WIDTH_PX * 1.5f)
	{
		bPlayerMadeSignificantMovement = true;
	}
	if (currMap == 1 && std::abs(PlayerPosition.position.y - NextLocation.y) > GRID_CELL_HEIGHT_PX * 2.5f)
	{
		bPlayerJumped = true;
	}

	// seeing if we can get rid of tutorial elements now
	if (currMap == 0 && bPlayerMadeSignificantMovement && bWorldShifted)
	{
		bShouldLoadLevel0Tutorial = false;

		for (int i = 0; i < registry.textImages.size(); i++)
		{
			EntitiesToRemove.push_back(registry.textImages.entities[i]);
		}
	}
	if (currMap == 1 && bPlayerJumped)
	{
		bShouldLoadLevel1Tutorial = false;
		for (int i = 0; i < registry.textImages.size(); i++)
		{
			TEXTURE_ASSET_ID CurrTexture = registry.textImages.components[i].TextImage;
			if (CurrTexture == TEXTURE_ASSET_ID::JumpInstructionsFut || CurrTexture == TEXTURE_ASSET_ID::JumpInstructionsPast)
			{
				EntitiesToRemove.push_back(registry.textImages.entities[i]);
			}
		}
	}
	if (currMap == 2 && bPaused)
	{
		bShouldLoadLevel2Tutorial = false;
		for (int i = 0; i < registry.textImages.size(); i++)
		{
			TEXTURE_ASSET_ID CurrTexture = registry.textImages.components[i].TextImage;
			if (CurrTexture == TEXTURE_ASSET_ID::PauseIntructionsFut || CurrTexture == TEXTURE_ASSET_ID::PauseIntructionsPast
				|| CurrTexture == TEXTURE_ASSET_ID::TutorialInstructionsFut || CurrTexture == TEXTURE_ASSET_ID::TutorialInstructionsPast)
			{
				EntitiesToRemove.push_back(registry.textImages.entities[i]);
			}
		}
	}
	handleInputBuffer();

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// level complete zoom in
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	if (LevelComplete)
	{
		assert(registry.screenStates.components.size() <= 1);
		
		// only play level_transition sfx if it hasn't been played already
		if (!SoundSystem::getInstance().isSoundEffectPlaying("level_transition"))
		{
			SoundSystem::getInstance().playSoundEffect("level_transition");
		}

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
			TimeSinceLastMajorMovement = 0.0f;

			SoundSystem::getInstance().stopSoundEffect("level_transition");

			PlayerPosition.position = NextLocation - vec2(0, Player_BB_HEIGHT * 0.5f) + vec2(0.0f, 3.0f);
			//std::cout << "entering new world at speed: " << PlayerMovement.velocity.y << std::endl;
			currMap = NextMap;
			world_level_filename = "level" + std::to_string(currMap) + ".txt";
			load_level(world_level_filename);

			// enable level select button
			toggleLevelSelectorButton(currMap, true);
			
			screen.vignetteScale = 1.0f;
			screen.vignetteCenter = vec3(PlayerPosition.position.x + (Player_BB_HEIGHT * 0.5f), PlayerPosition.position.y + (Player_BB_HEIGHT * 0.5f) + 3.0f * WINDOW_SCALE_PX, 1.0f);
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

	//std::cout << "Restarting..." << std::endl;

	if (!start_and_load_sounds()) {
		std::cerr << "ERROR: Failed to start or load sounds." << std::endl;
	}

	// Debugging for memory/component leaks
	registry.list_all_components();

	// Reset the game speed
	current_speed = 1.f;

	// M1: reset input buffer and frame count
	inputBuffer.clear();
	currFrame = 0;

	// remove everything except the main menu, pause menu, and level select buttons
	for (int i = (int)registry.positions.components.size() - 1; i >= 0; --i) {
		if (!registry.levelSelectButtons.has(registry.positions.entities[i]) 
			&& !registry.mainMenuButtons.has(registry.positions.entities[i])
			&& !registry.pauseMenuButtons.has(registry.positions.entities[i])
			&& !registry.pauseButtons.has(registry.positions.entities[i])) {
				registry.remove_all_components_of(registry.positions.entities[i]);
		}
	}
	for (int i = (int)registry.particles.size() - 1; i >= 0; --i) {
		registry.remove_all_components_of(registry.particles.entities[i]);
	}
	for (int i = (int)registry.ventParticles.size() - 1; i >= 0; --i) {
		registry.remove_all_components_of(registry.ventParticles.entities[i]);
	}
	for (int i = (int)registry.ventParticles.size() - 1; i >= 0; --i) {
		registry.remove_all_components_of(registry.ventParticles.entities[i]);
	}
	for (int i = (int)registry.lights.size() - 1; i >= 0; --i) {
		registry.remove_all_components_of(registry.lights.entities[i]);
	}
	// Remove all entities that we created
	// All that have a motion, we could also iterate over all bug, eagles, ... but that would be more cumbersome
	//while (registry.positions.entities.size() > 0)
	//	registry.remove_all_components_of(registry.positions.entities.back());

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

	if (registry.GlobalWorldCheck.size() == 0)
	{
		registry.GlobalWorldCheck.emplace(Entity());
	}
	
	LevelComplete = false;
	TimeSinceLastMajorMovement = 0.0f;

	createPlayer(renderer, { WINDOW_WIDTH_PX / 2, (WINDOW_HEIGHT_PX - (2.2 * Player_BB_HEIGHT)) / 2});
	// createPlayer(renderer, { WINDOW_WIDTH_PX / 2 - GRID_CELL_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2 - GRID_CELL_HEIGHT_PX / 2 });
	if (registry.textboxes.size() == 0)
	{
		CreateTextbox();
	}
	
	if (renderer->bDebugging && registry.selectables.size() == 0) {
		// TODO A2: create the selectable tiles for the tile-selector screen
		CreateSelectableTile(vec2(0.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(1.0f, 0.2f, 0.2f), SELECT_TILE_ID::BASE_TILE);
		CreateSelectableTile(vec2(1.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(0.0f, 0.2f, 1.0f), SELECT_TILE_ID::MOVING_TILE);
		CreateSelectableTile(vec2(2.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(0.0f, 0.8f, 0.8f), SELECT_TILE_ID::END_TILE);
		CreateSelectableTile(vec2(3.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(0.2f, 1.0f, 0.2f), SELECT_TILE_ID::MOVING_CART);
		CreateSelectableTile(vec2(4.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(0.5f, 0.5f, 0.5f), SELECT_TILE_ID::VENT_TILE);
		CreateSelectableTile(vec2(5.5f * GRID_CELL_WIDTH_PX, 0.5f * GRID_CELL_HEIGHT_PX), vec3(0.5f, 0.9f, 0.5f), SELECT_TILE_ID::LIGHT_TILE);
	}

	// creating tile map
	//load_map(currMap, NextLocation);

	registry.positions.get(registry.players.entities[0]).position = NextLocation - vec2(0, Player_BB_HEIGHT * 0.5f - 3.0f * WINDOW_SCALE_PX);
	registry.collisionStates.get(registry.players.entities[0]).bot = true;
	world_level_filename = "level" + std::to_string(currMap) + ".txt";
	load_level(world_level_filename);
	load_game_info();
	bShouldKeepFalling = false;

	registry.screenStates.components[0].vignetteScale = 0.0f;
	//registry.movements.get(registry.players.entities[0]).velocity.y = 0.0f;
}

vec2 convertFromTilePos(ivec2 tilePos) {
	return vec2(tilePos.x * GRID_CELL_WIDTH_PX + Player_BB_WIDTH * 0.5f, tilePos.y * GRID_CELL_HEIGHT_PX);
}

// TODO M4: to enable or disable level button. 
//			use this when player unlocks new level.
void WorldSystem::toggleLevelSelectorButton(int levelNum, bool isEnabled) {
	for (auto& button : registry.levelSelectButtons.entities) {
		auto& buttonComponent = registry.levelSelectButtons.get(button);

		if (buttonComponent.levelNum == levelNum && isEnabled) {
			buttonComponent.isEnabled = isEnabled;
			buttonComponent.originalColor = ENABLED_COLOUR;
			buttonComponent.hoverColor = HOVER_COLOUR;
			unlocked_levels[levelNum] = true;
			return;
		}
		else if (buttonComponent.levelNum == levelNum && !isEnabled) {
			buttonComponent.isEnabled = isEnabled;
			buttonComponent.originalColor = GREYED_OUT_COLOR;
			buttonComponent.hoverColor = GREYED_OUT_COLOR;
			unlocked_levels[levelNum] = false;
			return;
		}
	}
}

// TODO M4: use this to set the player's start position
void setPlayerStartPosition(int levelNum, ivec2 position) {
	for (auto& button : registry.levelSelectButtons.entities) {
		auto& buttonComponent = registry.levelSelectButtons.get(button);

		if (buttonComponent.levelNum == levelNum) {
			buttonComponent.playerStartPos = convertFromTilePos(position);
			return;
		}
	}
}

// TODO M3: after saving and loading is done, 
//			toggle the hardcoded "true" values
void WorldSystem::createLevelSelectorScreen() {
	vec2 defaultScale = vec2({ GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX });
	float xPosColumn1 = WINDOW_WIDTH_PX / 2 - 2.5 * (GRID_CELL_WIDTH_PX + 10.0f);
	float xPosColumn2 = WINDOW_WIDTH_PX / 2 - 1.5 * (GRID_CELL_WIDTH_PX + 10.0f);
	float xPosColumn3 = WINDOW_WIDTH_PX / 2 - 0.5 * (GRID_CELL_WIDTH_PX + 10.0f);
	float xPosColumn4 = WINDOW_WIDTH_PX / 2 + 0.5 * (GRID_CELL_WIDTH_PX + 10.0f);
	float xPosColumn5 = WINDOW_WIDTH_PX / 2 + 1.5 * (GRID_CELL_WIDTH_PX + 10.0f);
	float xPosColumn6 = WINDOW_WIDTH_PX / 2 + 2.5 * (GRID_CELL_WIDTH_PX + 10.0f);


	float yPosCluster1 = WINDOW_HEIGHT_PX / 2 - 1 * GRID_CELL_HEIGHT_PX - 10.0f;
	CreateLevelSelectButton(vec2(xPosColumn1, yPosCluster1), 0, convertFromTilePos(ivec2(6, 7)), defaultScale, unlocked_levels[0]);
	CreateLevelSelectButton(vec2(xPosColumn2, yPosCluster1), 1, convertFromTilePos(ivec2(0, 7)), defaultScale, unlocked_levels[1]);
	CreateLevelSelectButton(vec2(xPosColumn3, yPosCluster1), 2, convertFromTilePos(ivec2(0, 7)), defaultScale, unlocked_levels[2]);
	CreateLevelSelectButton(vec2(xPosColumn4, yPosCluster1), 3, convertFromTilePos(ivec2(0, 3)), defaultScale, unlocked_levels[3]);
	CreateLevelSelectButton(vec2(xPosColumn5, yPosCluster1), 4, convertFromTilePos(ivec2(0, 8)), defaultScale, unlocked_levels[4]);
	CreateLevelSelectButton(vec2(xPosColumn6, yPosCluster1), 5, convertFromTilePos(ivec2(13, 8)), defaultScale, unlocked_levels[5]);

	float yPosCluster2 = WINDOW_HEIGHT_PX / 2;
	CreateLevelSelectButton(vec2(xPosColumn1, yPosCluster2), 6, convertFromTilePos(ivec2(0, 8)), defaultScale, unlocked_levels[6]);
	CreateLevelSelectButton(vec2(xPosColumn2, yPosCluster2), 7, convertFromTilePos(ivec2(0, 8)), defaultScale, unlocked_levels[7]);
	CreateLevelSelectButton(vec2(xPosColumn3, yPosCluster2), 8, convertFromTilePos(ivec2(12, 8)), defaultScale, unlocked_levels[8]);
	CreateLevelSelectButton(vec2(xPosColumn4, yPosCluster2), 9, convertFromTilePos(ivec2(0, 8)), defaultScale, unlocked_levels[9]);
	CreateLevelSelectButton(vec2(xPosColumn5, yPosCluster2), 10, convertFromTilePos(ivec2(13, 8)), defaultScale, unlocked_levels[10]);
	CreateLevelSelectButton(vec2(xPosColumn6, yPosCluster2), 11, convertFromTilePos(ivec2(0, 3)), defaultScale, unlocked_levels[11]);

	float yPosCluster3 = WINDOW_HEIGHT_PX / 2 + 1 * GRID_CELL_HEIGHT_PX + 10.0f;
	CreateLevelSelectButton(vec2(xPosColumn1, yPosCluster3), 12, convertFromTilePos(ivec2(1, 8)), defaultScale, unlocked_levels[12]);
	CreateLevelSelectButton(vec2(xPosColumn2, yPosCluster3), 13, convertFromTilePos(ivec2(12, 8)), defaultScale, unlocked_levels[13]);
	CreateLevelSelectButton(vec2(xPosColumn3, yPosCluster3), 14, convertFromTilePos(ivec2(12, 8)), defaultScale, unlocked_levels[14]);
	CreateLevelSelectButton(vec2(xPosColumn4, yPosCluster3), 15, convertFromTilePos(ivec2(1, 8)), defaultScale, unlocked_levels[15]);
	CreateLevelSelectButton(vec2(xPosColumn5, yPosCluster3), 16, convertFromTilePos(ivec2(12, 8)), defaultScale, unlocked_levels[16]);
	CreateLevelSelectButton(vec2(xPosColumn6, yPosCluster3), 17, convertFromTilePos(ivec2(13, 8)), defaultScale, unlocked_levels[17]);

	float yPosCluster4 = WINDOW_HEIGHT_PX / 2 + 2 * GRID_CELL_HEIGHT_PX + 20.0f;
	CreateLevelSelectButton(vec2(xPosColumn1, yPosCluster4), 18, convertFromTilePos(ivec2(13, 8)), defaultScale, unlocked_levels[18]);
	CreateLevelSelectButton(vec2(xPosColumn2, yPosCluster4), 19, convertFromTilePos(ivec2(2, 6)), defaultScale, unlocked_levels[19]);
	CreateLevelSelectButton(vec2(xPosColumn3, yPosCluster4), 20, convertFromTilePos(ivec2(13, 3)), defaultScale, unlocked_levels[20]);
	// for testing only
	//CreateLevelSelectButton(vec2(xPosColumn4, yPosCluster4), 21, convertFromTilePos(ivec2(12, 8)), defaultScale, unlocked_levels[21]);
	CreateLevelSelectButton(vec2(xPosColumn4, yPosCluster4), 21, convertFromTilePos(ivec2(2, 2)), defaultScale, unlocked_levels[21]);


	// create back button
	vec2 backButtonScale = vec2(GRID_CELL_WIDTH_PX * 3, GRID_CELL_HEIGHT_PX);
	CreateLevelSelectButton(vec2(200.0f, WINDOW_HEIGHT_PX - 100.0f), -1, vec2(0.0f, 0.0f), backButtonScale, true);
}

void WorldSystem::createMainMenuScreen() {
	float button_width = GRID_CELL_WIDTH_PX * 5;
	float button_height = GRID_CELL_HEIGHT_PX;

	float x_pos = WINDOW_WIDTH_PX / 2;

	float start_y_pos = WINDOW_HEIGHT_PX / 2 - 1 * GRID_CELL_HEIGHT_PX - 15.0f;
	float resume_y_pos = WINDOW_HEIGHT_PX / 2;
	float level_select_y_pos = WINDOW_HEIGHT_PX / 2 + 1 * GRID_CELL_HEIGHT_PX + 15.0f;
	float quit_y_pos = WINDOW_HEIGHT_PX / 2 + 2 * GRID_CELL_HEIGHT_PX + 30.0f;

	vec2 start_scale = vec2({ button_width, button_height });
	vec2 resume_scale = vec2({ button_width, button_height});
	vec2 level_select_scale = vec2({ button_width, button_height });
	vec2 quit_scale = vec2({ button_width, button_height });

	createMainMenuButton(vec2(x_pos, start_y_pos), start_scale, "Start");
	createMainMenuButton(vec2(x_pos, resume_y_pos), resume_scale, "Resume");
	createMainMenuButton(vec2(x_pos, level_select_y_pos), level_select_scale, "Level Select");
	createMainMenuButton(vec2(x_pos, quit_y_pos), quit_scale, "Quit");
}

void WorldSystem::createPauseMenuScreen() {
	float button_width = GRID_CELL_WIDTH_PX * 5;
	float button_height = GRID_CELL_HEIGHT_PX;

	float x_pos = WINDOW_WIDTH_PX / 2;

	float resume_y_pos = WINDOW_HEIGHT_PX / 2 - 1 * (button_height + 10.0f);
	float restart_y_pos = WINDOW_HEIGHT_PX / 2;
	float main_menu_y_pos = WINDOW_HEIGHT_PX / 2 + 1 * (button_height + 10.0f);
	float level_select_y_pos = WINDOW_HEIGHT_PX / 2 + 2 * (button_height + 10.0f);

	vec2 button_scale = vec2({ button_width, button_height });

	CreatePauseMenuButton(vec2(x_pos, resume_y_pos), button_scale, "Resume");
	CreatePauseMenuButton(vec2(x_pos, restart_y_pos), button_scale, "Reset Level");
	CreatePauseMenuButton(vec2(x_pos, main_menu_y_pos), button_scale, "Main Menu");
	CreatePauseMenuButton(vec2(x_pos, level_select_y_pos), button_scale, "Level Select");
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
	float bb_scale = 0.40f;
	vec2 collisionThreshHold = vec2(GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX) * 0.1f;
	// loop over all collisions
	for (uint i = 0; i < collision_container.components.size(); i++) {
		const Entity& e = collision_container.entities[i];
		const Entity& other = collision_container.components[i].other;


	Movement& movement = registry.movements.get(other);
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
			if (std::abs(tilePosition.position.y - MovementEntityCalculatedPosition.y) >= (tilePosition.scale.y + motionEntityCollider.scale.y) * 0.4f || movement.velocity.y > PLAYER_MAX_SPEED)
			{
				// shift on first fall after ending
				if (bShouldShiftOnFall)
				{
					bShouldShiftOnFall = false;
					Shifting = true;
					registry.GlobalWorldCheck.components[0].InFuture = !registry.GlobalWorldCheck.components[0].InFuture;
				}

				bShouldMoveUp = true;
			}
			//std::cout << "fell on ground at speed: " << movement.velocity.y << std::endl;
			// falling
			if (movement.velocity.y > GRAVITY * 0.1f)
			{
				//std::cout << "fallen" << std::endl;
				if (registry.players.has(other) && bPreviouslyOnGround == false)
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
			if (std::abs(MovementEntityCalculatedPosition.y - tilePosition.position.y) >= tilePosition.scale.y * 0.7f)
			{
				bShouldMoveDown = true;
			}
			collisionState.top = true;
		}

		// vertical collision resolution
		if (bShouldMoveUp && !(collisionState.top && registry.players.has(e)))
		{
			motionPosition.position.y = tilePosition.position.y - abs(0.5f * tilePosition.scale.y) - abs(0.5f * motionEntityCollider.scale.y) - abs(motionEntityCollider.positionOffset.y);
		}
		if (bShouldMoveDown && !collisionState.bot)
		{
			motionPosition.position.y = tilePosition.position.y + abs(0.5f * tilePosition.scale.y + 0.5f * motionEntityCollider.scale.y) - 0.8f * abs(motionEntityCollider.positionOffset.y);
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
			if (std::abs(MovementEntityCalculatedPosition.x - tilePosition.position.x) >= tilePosition.scale.x * 0.7f)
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
			if (std::abs(tilePosition.position.x - MovementEntityCalculatedPosition.x) >= tilePosition.scale.x * 0.7f)
			{
				bShouldMoveLeft = true;
			}
			else 
			{
				collisionState.right = true;
			}
		}
		// horizontal collision resolution
		if (bShouldMoveRight && !collisionState.right)
		{
			motionPosition.position.x = tilePosition.position.x + abs(0.5f * tilePosition.scale.x) + abs(0.5f * motionEntityCollider.scale.x);
		}
		if (bShouldMoveLeft && !collisionState.left)
		{
			motionPosition.position.x = tilePosition.position.x - abs(0.5f * tilePosition.scale.x) - abs(0.5f * motionEntityCollider.scale.x);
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
	}
	else if (registry.players.has(other)) {
		// can only apply to player
		Position& playerPosition = registry.positions.get(other);
		AABBCollider& tilePosition = registry.aabbColliders.get(e);
		AABBCollider& playerColliderPosition = registry.aabbColliders.get(other);
		vec2 PlayerCalculatedPosition = playerColliderPosition.position + playerColliderPosition.positionOffset;

			// path on right side of map
		if ((tilePosition.position.x > WINDOW_WIDTH_PX * 0.95 &&
				movement.velocity.x > 0 &&
				PlayerCalculatedPosition.x > WINDOW_WIDTH_PX - GRID_CELL_WIDTH_PX * 0.25) ||
			// path on left side of map
			(tilePosition.position.x < WINDOW_WIDTH_PX * 0.1 &&
				movement.velocity.x < 0 &&
				PlayerCalculatedPosition.x < GRID_CELL_WIDTH_PX * 0.25) || 
			// path on bottom side of map
			(tilePosition.position.y < WINDOW_HEIGHT_PX * 0.1 &&
				movement.velocity.y < 0 &&
				PlayerCalculatedPosition.y < GRID_CELL_HEIGHT_PX * 0.1) || 
			// path on top side of map
			(tilePosition.position.y > WINDOW_HEIGHT_PX * 0.9 &&
				movement.velocity.y > 0 &&
				PlayerCalculatedPosition.y > WINDOW_HEIGHT_PX - GRID_CELL_HEIGHT_PX * 0.1)) {
			LevelComplete = true;
			ExitTile& exit = registry.exitTiles.get(e);
			NextMap = exit.MoveToNextMap;
			NextLocation = exit.outPos;

			if (currMap == 21 && NextMap == 18)
			{
				bEndingAnimation = true;
				SoundSystem::getInstance().stopMusic("background_music");
			}
			else if (NextMap == 22)
			{
				SoundSystem::getInstance().playMusic("background_music");
			}
		}
	}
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

bool WorldSystem::read_next_readable_line(const std::string& filename) {
	//std::cout << "Reading from readable file: " << filename << std::endl;

	Textbox& textbox = registry.textboxes.components[0];

	std::string fullFile = readableFullPath + filename;
	std::ifstream level_file(fullFile);

	while (!textbox.text.empty()) {
		textbox.text.pop_back();
	}

	if (level_file.is_open())
	{
		std::string line;

		for (int i = 0; i < currentReadableLine; i++) {
			if (!level_file.eof()) {
				std::getline(level_file, line);
			}
			else {
				assert("Impossible to have previously read until `currentReadableLine`, as the file is not long enough.");
			}
		}

		// read 3 lines from the file
		for (int i = 0; i < 3; i++) {
			if (!level_file.eof()) {
				std::getline(level_file, line);
				textbox.text.push_back(line);
				currentReadableLine++;
			}
			else {
				currentReadableLine = -1;
				break;
			}
		}
		level_file.close();
		return true;
	}
	return false;
}

bool WorldSystem::save_level(const std::string& filename) {

	//std::cout << "Saving level file: " << filename << std::endl;

	// TODO: save the non-selectable tiles using the correct format for loading
	std::string fullFile = LevelFullPath + filename;

	std::ofstream SaveFile(fullFile);

	// Write to the file
	auto& Tiles = registry.tiles;
	for (uint i = 0; i < Tiles.components.size(); i++)
	{
		Entity& e = Tiles.entities[i];
		Tile& t = Tiles.components[i];
		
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
	auto& carts = registry.carts;
	for (uint i = 0; i < carts.components.size(); i++)
	{
		Cart& c = carts.components[i];

		SaveFile << "cart " << (int)(c.StartingPosition.x / GRID_CELL_WIDTH_PX) << " " << (int)(c.StartingPosition.y / GRID_CELL_HEIGHT_PX) << "\n";
	}

	auto& vents = registry.vents;
	for (uint i = 0; i < vents.components.size(); i++)
	{
		Entity& e = vents.entities[i];
		VentTiles& v = vents.components[i];

		SaveFile << "vent " << (int)(v.VentStart.x / GRID_CELL_WIDTH_PX) << " " << (int)(v.VentStart.y / GRID_CELL_HEIGHT_PX) << " " << v.VentLength << 
			" " << v.VentDir.x << " " << v.VentDir.y << "\n"; 
	}

	auto& lights = registry.lights;
	for (uint i = 0; i < lights.components.size(); i++)
	{
		Entity& e = lights.entities[i];
		if (!carts.has(e))
		{
			Light& l = lights.components[i];

			SaveFile << "light " << (int)(l.Position.x / GRID_CELL_WIDTH_PX) << " " << (int)(l.Position.y / GRID_CELL_HEIGHT_PX) << "\n";
		}
	}

	/*if (bShouldSavePlayerPosition)
	{
		auto& players = registry.players;
		Entity& e = players.entities[0];
		Player& p = players.get(e);
		Position& pos = registry.positions.get(e);
		SaveFile << "player " << (int)(pos.position.x / GRID_CELL_WIDTH_PX) << " " << (int)(pos.position.y / GRID_CELL_HEIGHT_PX) << "\n";
	}*/

	// Close the file
	SaveFile.close();
	return true;
}

// for exporting unlocked levels to file
static unsigned int bool_vec_to_uint(std::vector<bool> unlocked_levels) {
	unsigned int value = 0;
	for (int i = 0; i < 32; ++i) {
		if (unlocked_levels[i]) {
			value |= (1u << i);
		}
	}
	return value;
}

// for importing unlocked levels from file
static std::vector<bool> int_to_bool_vec(int value) {
	std::vector<bool> unlocked_levels(32);
	for (int i = 0; i < 32; ++i) {
		unlocked_levels[i] = (value >> i) & 1;
	}
	return unlocked_levels;
}

bool WorldSystem::save_game_info()
{
	std::string fullFile = LevelFullPath + "saveFile.txt";

	std::ofstream SaveFile(fullFile);

	// tutorial saving
	SaveFile << "level0Tutorial " << bShouldLoadLevel0Tutorial << "\n";
	SaveFile << "level1Tutorial " << bShouldLoadLevel1Tutorial << "\n";
	SaveFile << "level2Tutorial " << bShouldLoadLevel2Tutorial << "\n";

	auto& players = registry.players;
	Entity& e = players.entities[0];
	Player& p = players.get(e);
	Position& pos = registry.positions.get(e);
	SaveFile << "player " << (int)(pos.position.x / GRID_CELL_WIDTH_PX) << " " << (int)(pos.position.y / GRID_CELL_HEIGHT_PX) << " " << NextMap << "\n";
	
	// save level progression
	unsigned int levels = bool_vec_to_uint(unlocked_levels);
	SaveFile << "levels " << levels << "\n";
	return true;
}

bool WorldSystem::load_game_info()
{
	std::string fullFile = LevelFullPath + "saveFile.txt";
	std::ifstream level_file(fullFile);

	if (level_file.is_open())
	{
		std::string line;

		std::string type;
		int tile_x;
		int tile_y;
		int NextMap;

		while (!level_file.eof())
		{
			std::getline(level_file, line);

			//reset
			type = "";
			tile_x = 0;
			tile_y = 0;
			NextMap = -1;

			if (line.length() > 0)
			{
				std::stringstream ss_line(line);
				ss_line >> type >> tile_x >> tile_y >> NextMap;
				if (type == "level0Tutorial")
				{
					bShouldLoadLevel0Tutorial = tile_x;
				}
				else if (type == "level1Tutorial")
				{
					bShouldLoadLevel1Tutorial = tile_x;
				}
				else if (type == "level2Tutorial")
				{
					bShouldLoadLevel2Tutorial = tile_x;
				}
				else if (type == "player")
				{
					PlayerSavedLocation = vec2(tile_x, tile_y);
					SavedLevel = NextMap;
				}
				else if (type == "levels") {
					unlocked_levels = int_to_bool_vec(tile_x);
					for (size_t i = 0; i < unlocked_levels.size(); ++i) {
						std::cout << unlocked_levels[i] << " ";
					}
				}
			}
		}
		level_file.close();

		return true;
	}
	return false;
}

bool WorldSystem::load_level(const std::string& filename) {
	bShouldKeepFalling = false;

	for (Entity e : registry.tiles.entities)
	{
		registry.remove_all_components_of(e);
	}
	for (auto& cart : registry.carts.entities) {
		registry.remove_all_components_of(cart);
	}
	for (auto& textImages : registry.textImages.entities) {
		registry.remove_all_components_of(textImages);
	}
	for (auto& vent : registry.vents.entities) {
		registry.remove_all_components_of(vent);
	}
	for (auto& ventParticle : registry.ventParticles.entities) {
		registry.remove_all_components_of(ventParticle);
	}
	for (auto& particle : registry.particles.entities) {
		registry.remove_all_components_of(particle);
	}
	for (auto& readable : registry.readables.entities) {
		registry.readables.remove(readable);
	}
	for (auto& light : registry.lights.entities) {
		registry.remove_all_components_of(light);
	}
	registry.screenStates.components[0].screenTexture = (SCREEN_TEXTURE_ASSET_ID) std::min(currMap * 2 + 1, screen_texture_count);

	//std::cout << "Loading level file: " << filename << std::endl;
	// TODO: clear the current (non-selectable) tile Entities
	// TODO: open the file, read each line, and create a level tile
	// FORMAT: tile <tile-x> <tile-y> <TEXTURE_ASSET_ID>

	std::string fullFile = LevelFullPath + filename;
	std::ifstream level_file(fullFile);

	if (level_file.is_open())
	{
		std::string line;

		std::string type;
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
			type = "";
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
				ss_line >> type >> tile_x >> tile_y >> NextMap >> exit_x >> exit_y >> moving >> move_start_x >> move_start_y >> move_end_x >> move_end_y >> inFuture;
				if (type == "tile")
				{
					//ss_line >> tile >> tile_x >> tile_y >> NextMap >> exit_x >> exit_y >> moving >> inFuture;
					//std::cout << "tile x: " << tile_x << "     tile y: " << tile_y << "     tile texture: " << tile_texture << std::endl;
					//CreateTile(vec2(tile_x, tile_y), vec2(exit_x, exit_y), vec2(), vec2(), NextMap, inFuture, NextMap, moving);
					CreateTile(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX),
						vec2((exit_x + 0.5f) * GRID_CELL_WIDTH_PX, (exit_y + 0.5f) * GRID_CELL_HEIGHT_PX),
						vec2((move_start_x + 0.5f) * GRID_CELL_WIDTH_PX, (move_start_y + 0.5f) * GRID_CELL_HEIGHT_PX),
						vec2((move_end_x + 0.5f) * GRID_CELL_WIDTH_PX, (move_end_y + 0.5f) * GRID_CELL_HEIGHT_PX), true, inFuture, NextMap, moving);
				}
				else if (type == "cart")
				{
					CreateCart(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX));
				}
				else if (type == "vent")
				{
					CreateVent(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX), NextMap, vec2(exit_x, exit_y));
				}
				else if (type == "light")
				{
					CreateLight(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX));
				}
				//else if (type == "player")
				//{
				//	// only create one copy of the player
				//	for (auto& player : registry.players.entities) {
				//		registry.remove_all_components_of(player);
				//	}
				//	createPlayer(renderer, vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y) * GRID_CELL_HEIGHT_PX));
				//}
			}
		}
		level_file.close();

		// hardcoded cart (file doesn't support floats):
		if (filename == "level14.txt") {
			CreateCart(vec2((7.5 + 0.5f) * GRID_CELL_WIDTH_PX, (3 + 0.5f) * GRID_CELL_HEIGHT_PX));
		} 

		// hardcoded tutorial text:
		if (filename == "level0.txt" && bShouldLoadLevel0Tutorial) {

			CreateTextImage(vec2((6 + 0.5) * GRID_CELL_WIDTH_PX, (3 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::MoveInstructionsPast, false);
			CreateTextImage(vec2((6 + 0.5) * GRID_CELL_WIDTH_PX, (3 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::MoveInstructionsFut, true);

			CreateTextImage(vec2((6 + 0.5) * GRID_CELL_WIDTH_PX, (5 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::ShiftInstructionsPast, false);
			CreateTextImage(vec2((6 + 0.5) * GRID_CELL_WIDTH_PX, (5 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::ShiftInstructionsFut, true);
			//bShouldLoadLevel0Tutorial = false;
		}
		else if (filename == "level1.txt" && bShouldLoadLevel1Tutorial) {

			CreateTextImage(vec2((5 + 0.5) * GRID_CELL_WIDTH_PX, (2 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::JumpInstructionsPast, false);
			CreateTextImage(vec2((5 + 0.5) * GRID_CELL_WIDTH_PX, (2 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::JumpInstructionsFut, true);
			//bShouldLoadLevel1Tutorial = false;
		}
		else if (filename == "level2.txt" && bShouldLoadLevel2Tutorial) {

			CreateTextImage(vec2((3 + 0.5) * GRID_CELL_WIDTH_PX, (2 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::PauseIntructionsPast, false);
			CreateTextImage(vec2((3 + 0.5) * GRID_CELL_WIDTH_PX, (2 + 0.5f) * GRID_CELL_HEIGHT_PX),
				vec2((5.5) * GRID_CELL_WIDTH_PX, (0.75) * GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::PauseIntructionsFut, true);

			CreateTextImage(vec2((11)* GRID_CELL_WIDTH_PX, (2 + 0.5f)* GRID_CELL_HEIGHT_PX),
				vec2((5.5)* GRID_CELL_WIDTH_PX, (0.75)* GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::TutorialInstructionsPast, false);
			CreateTextImage(vec2((11)* GRID_CELL_WIDTH_PX, (2 + 0.5f)* GRID_CELL_HEIGHT_PX),
				vec2((5.5)* GRID_CELL_WIDTH_PX, (0.75)* GRID_CELL_HEIGHT_PX),
				TEXTURE_ASSET_ID::TutorialInstructionsFut, true);
			//bShouldLoadLevel1Tutorial = false;
		}

		// hardcoded readable creation
		if (filename == "level1.txt") {
			CreateReadable(vec2((10 + 0.5f) * GRID_CELL_WIDTH_PX, (7 + 0.5f) * GRID_CELL_HEIGHT_PX), 0);
		}
		else if (filename == "level3.txt") {
			CreateReadable(vec2((2 + 0.5f) * GRID_CELL_WIDTH_PX, (3 + 0.5f) * GRID_CELL_HEIGHT_PX), 1);
		}
		else if (filename == "level5.txt") {
			CreateReadable(vec2((2 + 0.5f) * GRID_CELL_WIDTH_PX, (8 + 0.5f) * GRID_CELL_HEIGHT_PX), 2);
		}
		else if (filename == "level9.txt") {
			CreateReadable(vec2((11 + 0.5f) * GRID_CELL_WIDTH_PX, (8 + 0.5f) * GRID_CELL_HEIGHT_PX), 3);
		}
		else if (filename == "level11.txt") {
			CreateReadable(vec2((11 + 0.5f) * GRID_CELL_WIDTH_PX, (3 + 0.5f) * GRID_CELL_HEIGHT_PX), 4);
		}
		else if (filename == "level12.txt") {
			CreateReadable(vec2((2 + 0.5f) * GRID_CELL_WIDTH_PX, (3 + 0.5f) * GRID_CELL_HEIGHT_PX), 5);
		}
		else if (filename == "level15.txt") {
			CreateReadable(vec2((6 + 0.5f) * GRID_CELL_WIDTH_PX, (8 + 0.5f) * GRID_CELL_HEIGHT_PX), 6);
		}
		else if (filename == "level16.txt") {
			CreateReadable(vec2((6 + 0.5f) * GRID_CELL_WIDTH_PX, (8 + 0.5f) * GRID_CELL_HEIGHT_PX), 7);
		}
		else if (filename == "level20.txt") {
			CreateReadable(vec2((10 + 0.5f) * GRID_CELL_WIDTH_PX, (6 + 0.5f) * GRID_CELL_HEIGHT_PX), 8);
		}
		else if (filename == "level21.txt") {
			CreateReadable(vec2((10 + 0.5f) * GRID_CELL_WIDTH_PX, (8 + 0.5f) * GRID_CELL_HEIGHT_PX), 9);
		}

		if (currMap == 22)
		{
			renderer->bRenderingTeamCredits = true;
			renderer->bRenderingExternalCredits = false;
		}
		else if (currMap == 23)
		{
			renderer->bRenderingTeamCredits = false;
			renderer->bRenderingExternalCredits = true;
		}
		else
		{
			renderer->bRenderingTeamCredits = false;
			renderer->bRenderingExternalCredits = false;
		}
		return true;
	}
	return false;
}

// on key callback
void WorldSystem::on_key(int key, int, int action, int mod) {

	// exit game w/ ESC
	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE) {
		if (game_screen == GAME_SCREEN_ID::MAIN_MENU) {
			save_game_info();
			close_window();
		}
		else if (game_screen == GAME_SCREEN_ID::LEVEL_SELECTOR) {
			game_screen = GAME_SCREEN_ID::MAIN_MENU;
		}
		else if (game_screen == GAME_SCREEN_ID::PAUSE_MENU) {
			game_screen = GAME_SCREEN_ID::PLAYING;
		}
		else if (game_screen == GAME_SCREEN_ID::READABLE_DISPLAY)
		{
			currentReadableLine = -1;
			currentReadableFile = -1;
			game_screen = GAME_SCREEN_ID::PLAYING;
			for (uint i = 0; i < registry.textImages.size(); i++) {
				Entity& textImageEntity = registry.textImages.entities[i];
				TextImage& textImage = registry.textImages.get(textImageEntity);
				if (textImage.TextImage == TEXTURE_ASSET_ID::TextboxPast) {
					registry.remove_all_components_of(textImageEntity);
					break;
				}
			}
		} 
		else if (renderer->bRenderingExternalCredits) {
			currMap = -1;
			NextMap = -1;
			save_game_info();
			game_screen = GAME_SCREEN_ID::MAIN_MENU;
		}
		else if (currMap < 22 && !bEndingAnimation) {
			save_game_info();
			game_screen = GAME_SCREEN_ID::PAUSE_MENU;
			bPaused = true;
		}
	}

	// Resetting game
	if (action == GLFW_RELEASE && key == GLFW_KEY_R) {
		if (game_screen == GAME_SCREEN_ID::PLAYING && !renderer->bRenderingExternalCredits && !renderer->bRenderingTeamCredits &&!bEndingAnimation)
		{
			int w, h;
			glfwGetWindowSize(window, &w, &h);
			LevelComplete = true;
			NextMap = currMap;
			TimeSinceLastMajorMovement = 0.0f;
			//restart_game();
		}
	}

	// Resetting game tutorials
	if (action == GLFW_RELEASE && key == GLFW_KEY_T && currMap < 3 && !renderer->bRenderingExternalCredits && !renderer->bRenderingTeamCredits && !bEndingAnimation) {
		bShouldLoadLevel0Tutorial = true;
		bShouldLoadLevel1Tutorial = true;
		bShouldLoadLevel2Tutorial = true;
		bPlayerMadeSignificantMovement = false;
		bPlayerShiftedWorld = false;
		bPlayerJumped = false;
		bPaused = false;

		LevelComplete = true;
		NextMap = currMap;

		TimeSinceLastMajorMovement = 0.0f;
	}

	if (key == GLFW_KEY_ENTER && action == GLFW_RELEASE && (renderer->bRenderingExternalCredits || renderer->bRenderingTeamCredits))
	{
		bShouldKeepFalling = true;
		bShouldShiftOnFall = true;
	}

	/*if (action == GLFW_RELEASE && key == GLFW_KEY_E) {
		LevelComplete = !LevelComplete;
	}*/
	// referencing player
	Player& Player = registry.players.components[0];
	Entity& PlayerEntity = registry.players.entities[0];
	Movement& PlayerMotion = registry.movements.get(PlayerEntity);
	Position& PlayerPosition = registry.positions.get(PlayerEntity);

	// only register player actions when playing
	if (game_screen != GAME_SCREEN_ID::MAIN_MENU && game_screen != GAME_SCREEN_ID::LEVEL_SELECTOR && game_screen != GAME_SCREEN_ID::READABLE_DISPLAY) {
		if (action == GLFW_PRESS && (key == GLFW_KEY_A || key == GLFW_KEY_LEFT || key == GLFW_KEY_D || key == GLFW_KEY_RIGHT) && currMap < 22 && !bEndingAnimation)
		{
			inputBuffer[key] = true;

		}

		if ((key == GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT) && currMap < 22 && !bEndingAnimation)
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

		if (action == GLFW_PRESS && key == GLFW_KEY_E 
			&& !registry.GlobalWorldCheck.components[0].InFuture
			&& !Player.stuckInWall) {
			for (uint i = 0; i < registry.readables.size(); i++)
			{
				Readable& readable = registry.readables.components[i];

				if (readable.bPlayerOn) {
					game_screen = GAME_SCREEN_ID::READABLE_DISPLAY;

					readable.bPlayerOn = true;
					currentReadableFile = readable.readable_id;
					currentReadableLine = 0;
					readable_filename = "readable" + std::to_string(currentReadableFile) + ".txt";
					read_next_readable_line(readable_filename);

					CreateTextImage(vec2((6.5 + 0.5) * GRID_CELL_WIDTH_PX, (8.4 + 0.5f) * GRID_CELL_HEIGHT_PX),
						vec2((13.5) * GRID_CELL_WIDTH_PX, (2.0) * GRID_CELL_HEIGHT_PX),
						TEXTURE_ASSET_ID::TextboxPast, false);

					inputBuffer[GLFW_KEY_D] = false;
					inputBuffer[GLFW_KEY_RIGHT] = false;
					inputBuffer[GLFW_KEY_A] = false;
					inputBuffer[GLFW_KEY_LEFT] = false;
					PlayerMotion.velocity.x = 0.0f;
				}
			}
		}
	}
	else if (game_screen == GAME_SCREEN_ID::READABLE_DISPLAY) {
		if (action == GLFW_PRESS && key == GLFW_KEY_E && !registry.GlobalWorldCheck.components[0].InFuture) {
			read_next_readable_line(readable_filename);
			if (currentReadableLine == -1) {
				currentReadableFile = -1;
				game_screen = GAME_SCREEN_ID::PLAYING;
				for (uint i = 0; i < registry.textImages.size(); i++) {
					Entity& textImageEntity = registry.textImages.entities[i];
					TextImage& textImage = registry.textImages.get(textImageEntity);
					if (textImage.TextImage == TEXTURE_ASSET_ID::TextboxPast) {
						registry.remove_all_components_of(textImageEntity);
						break;
					}
				}
			}
		}
	}

	// debugging actions
	if (renderer->bDebugging)
	{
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

		// U - level selector
		if (key == GLFW_KEY_U && action == GLFW_PRESS) {
			if (game_screen == GAME_SCREEN_ID::PLAYING) {
				game_screen = GAME_SCREEN_ID::LEVEL_SELECTOR;
			}
			else if (game_screen == GAME_SCREEN_ID::LEVEL_SELECTOR) {
				game_screen = GAME_SCREEN_ID::PLAYING;
			}
		}

		if (key == GLFW_KEY_K) {
			if (action == GLFW_RELEASE) {
				bShouldSavePlayerPosition = false;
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
			registry.positions.get(registry.players.entities[0]).position = vec2(0, 0);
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
			&& coyoteTime < MAX_COYOTE_TIME && !CollisionState.top && !Player.stuckInWall) {
			PlayerMotion.velocity.y = JUMP_STRENGTH;
			bShouldJump = true;
			Player.isOnGround = false;
			CollisionState.bot = false;
			inputBuffer[key] = false;
		}
		// world shift
		if (game_screen != GAME_SCREEN_ID::MAIN_MENU && game_screen != GAME_SCREEN_ID::LEVEL_SELECTOR) {
			if (state && (key == GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT) && !Shifting) {
				registry.GlobalWorldCheck.components[0].InFuture = !registry.GlobalWorldCheck.components[0].InFuture;
				Shifting = true;
				inputBuffer[key] = false;
			}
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

void WorldSystem::handleLevelButtons(int action) {
	/* ignore first click so that a level is not immediately loaded when switching
	 * from main menu to level selector
	*/ 
	if (justSwitchedScreen) {
		justSwitchedScreen = false;
		return;
	}

	if (game_screen == GAME_SCREEN_ID::LEVEL_SELECTOR) {
		//// enable levels based on savefile
		//for (auto& button : registry.levelSelectButtons.entities) {
		//	auto& buttonComponent = registry.levelSelectButtons.get(button);
		//	auto& color = registry.colors.get(button);
		//	if (buttonComponent.levelNum <= SavedLevel) {
		//		buttonComponent.isEnabled = true;
		//		buttonComponent.originalColor = ENABLED_COLOUR;
		//		buttonComponent.hoverColor = HOVER_COLOUR;
		//	}
		//}

		for (auto& button : registry.levelSelectButtons.entities) {
			auto& buttonComponent = registry.levelSelectButtons.get(button);
			auto& transform = registry.positions.get(button);
			auto& color = registry.colors.get(button);
			float sizeX = transform.scale.x / 2;
			float sizeY = transform.scale.y / 2;

			if ((transform.position.x - sizeX <= mouse_pos_x)
				&& (mouse_pos_x <= transform.position.x + sizeX)
				&& (transform.position.y - sizeY <= mouse_pos_y)
				&& (mouse_pos_y <= transform.position.y + sizeY)) {
				color = buttonComponent.hoverColor;
				if (action == GLFW_PRESS && buttonComponent.isEnabled) {
					SoundSystem::getInstance().playSoundEffect("mouse_click_2", 0);

					if (buttonComponent.levelNum == -1) {
						game_screen = prev_ui_screen;
					}
					else {
						std::string levelFile = "level" + std::to_string(buttonComponent.levelNum) + ".txt";

						currMap = buttonComponent.levelNum;
						world_level_filename = "level" + std::to_string(currMap) + ".txt";
						load_level(levelFile);

						registry.GlobalWorldCheck.components[0].InFuture = false;
						auto& player = registry.players.entities[0];
						auto& playerTransform = registry.positions.get(player);
						playerTransform.position = buttonComponent.playerStartPos;
						NextLocation = buttonComponent.playerStartPos + vec2(0, Player_BB_HEIGHT * 0.5f) + vec2(0.0f, 3.0f);
						game_screen = GAME_SCREEN_ID::PLAYING;
					}
				}
			} else {
				color = buttonComponent.originalColor;
			}
		}
	}
}

// check if a save file exists
bool saveFileExists()
{
	const fs::path save_dir{ std::string(PROJECT_SOURCE_DIR) + "//data//levels//save" };
	return !fs::is_empty(save_dir);
}

void WorldSystem::handleMainMenuButtons(int action) {
	if (game_screen == GAME_SCREEN_ID::MAIN_MENU) {
		for (auto& button_entity : registry.mainMenuButtons.entities) {
			auto& button = registry.mainMenuButtons.get(button_entity);
			auto& transform = registry.positions.get(button_entity);
			auto& color = registry.colors.get(button_entity);
			float size_x = transform.scale.x / 2;
			float size_y = transform.scale.y / 2;

			// TODO: disable resume button until save file is present
			if (button.text == "Resume" && (PlayerSavedLocation.x == -1 || SavedLevel == -1)) {
				button.isEnabled = false;
				color = button.greyedOutColor;

				continue;
			} else {
				button.isEnabled = true;
			}
			
			// check if button has been clicked
			if ((transform.position.x - size_x <= mouse_pos_x)
				&& (mouse_pos_x <= transform.position.x + size_x)
				&& (transform.position.y - size_y <= mouse_pos_y)
				&& (mouse_pos_y <= transform.position.y + size_y)) 
			{

				color = button.hoverColor;

				// check if button is enabled
				if (button.isEnabled) 
				{
					if (action == GLFW_PRESS) 
					{
						SoundSystem::getInstance().playSoundEffect("mouse_click_1", 0);

						std::cout << "pressed button: " << button.text << std::endl;

						if (button.text == "Start") 
						{
							registry.GlobalWorldCheck.components[0].InFuture = false;
							vec2 playerPosition = convertFromTilePos(ivec2(6.f, 7.f));
							NextLocation = playerPosition + vec2(0, Player_BB_HEIGHT * 0.5f) + vec2(0.0f, 3.0f);
							registry.positions.get(registry.players.entities[0]).position = playerPosition;
							currMap = 0;
							game_screen = GAME_SCREEN_ID::PLAYING;
							load_level("level0.txt");
							// reset level select screen
							for (int i = 1; i < 22; i++) {
								toggleLevelSelectorButton(i, false);
							}
						}
						else if (button.text == "Resume") 
						{
							// TODO: load correct level from save file
							const fs::path save_dir{ std::string(PROJECT_SOURCE_DIR) + "//data//levels//save" };

							game_screen = GAME_SCREEN_ID::PLAYING;
							currMap = SavedLevel;
							restart_game();
							registry.positions.get(registry.players.entities[0]).position = vec2(PlayerSavedLocation.x * GRID_CELL_WIDTH_PX, PlayerSavedLocation.y * GRID_CELL_HEIGHT_PX);
						}
						else if (button.text == "Level Select") 
						{
							prev_ui_screen = GAME_SCREEN_ID::MAIN_MENU;
							game_screen = GAME_SCREEN_ID::LEVEL_SELECTOR;
							justSwitchedScreen = true;
						}
						else 
						{
							close_window();
						}
					}
				}
			}
			else {
				color = button.originalColor;
			}
		}
	}
}

void WorldSystem::handlePauseButtons(int action) {
	if (game_screen == GAME_SCREEN_ID::PAUSE_MENU) {
		for (auto& button : registry.pauseMenuButtons.entities) {
			auto& buttonComponent = registry.pauseMenuButtons.get(button);
			auto& transform = registry.positions.get(button);
			auto& color = registry.colors.get(button);
			float sizeX = transform.scale.x / 2;
			float sizeY = transform.scale.y / 2;

			if ((transform.position.x - sizeX <= mouse_pos_x)
				&& (mouse_pos_x <= transform.position.x + sizeX)
				&& (transform.position.y - sizeY <= mouse_pos_y)
				&& (mouse_pos_y <= transform.position.y + sizeY)) {
				color = buttonComponent.hoverColor;
				if (action == GLFW_PRESS) {
					SoundSystem::getInstance().playSoundEffect("mouse_click_2", 0);

					if (buttonComponent.text == "Resume") {
						game_screen = GAME_SCREEN_ID::PLAYING;
					} else if (buttonComponent.text == "Reset Level") {
						TimeSinceLastMajorMovement = 0.0f;
						LevelComplete = true;
						NextMap = currMap;
						game_screen = GAME_SCREEN_ID::PLAYING;
					} else if (buttonComponent.text == "Main Menu") {
						//// remove old save file
						//const fs::path save_dir{ std::string(PROJECT_SOURCE_DIR) + "//data//levels//save" };
						//for (const auto& entry : fs::directory_iterator(save_dir)) {
						//	fs::remove(entry.path());
						//}
						//// save game state as file
						//world_level_filename = "level" + std::to_string(currMap) + ".txt";
						//bShouldSavePlayerPosition = true;
						//save_level("save//" + world_level_filename);
						save_game_info();
						game_screen = GAME_SCREEN_ID::MAIN_MENU;
						load_game_info();
					} else if (buttonComponent.text == "Level Select") {
						prev_ui_screen = GAME_SCREEN_ID::PAUSE_MENU;
						game_screen = GAME_SCREEN_ID::LEVEL_SELECTOR;
					}
				}
			} else {
				color = buttonComponent.originalColor;
			}
		}
	}
}

void WorldSystem::handlePauseButton(int action) {

	if (game_screen == GAME_SCREEN_ID::PLAYING && !bEndingAnimation && currMap < 22) {
		for (auto& button : registry.pauseButtons.entities) {
			PauseButton& buttonComponent = registry.pauseButtons.get(button);
			auto& transform = registry.positions.get(button);
			auto& color = registry.colors.get(button);
			float sizeX = transform.scale.x / 2;
			float sizeY = transform.scale.y / 2;

			if ((transform.position.x - sizeX <= mouse_pos_x)
				&& (mouse_pos_x <= transform.position.x + sizeX)
				&& (transform.position.y - sizeY <= mouse_pos_y)
				&& (mouse_pos_y <= transform.position.y + sizeY)) {
				color = buttonComponent.hoverColor;
				if (action == GLFW_PRESS) {
					SoundSystem::getInstance().playSoundEffect("mouse_click_2", 0);
					game_screen = GAME_SCREEN_ID::PAUSE_MENU;
					bPaused = true;
				}
			}
			else {
				color = buttonComponent.originalColor;
			}
		}
	}
}

void WorldSystem::forceJump(Player& player, Movement& PlayerMotion)
{
	PlayerMotion.velocity.y = JUMP_STRENGTH;
	bShouldJump = true;
	player.isOnGround = false;
}

bool WorldSystem::GetLevelComplete()
{
	return LevelComplete;
}

void WorldSystem::PlayShiftingSoundEffect()
{
	SoundSystem::getInstance().playSoundEffect("shifting_to_past", 0);
}

void WorldSystem::PlayShiftingFutSoundEffect()
{
	SoundSystem::getInstance().stopSoundEffect("stuck", 0);
	SoundSystem::getInstance().playSoundEffect("shifting_to_future", 0);
}

void WorldSystem::PlayStuckSoundEffect()
{
	SoundSystem::getInstance().playSoundEffect("stuck", 0);
}

void WorldSystem::on_mouse_move(vec2 mouse_position) {

	// record the current mouse position
	mouse_pos_x = mouse_position.x;
	mouse_pos_y = mouse_position.y;

	// for button hovering
	handleMainMenuButtons(0);
	handleLevelButtons(0);
	handlePauseButtons(0);
	handlePauseButton(0);
}

void WorldSystem::on_mouse_button_pressed(int button, int action, int mods) {

	if (action == GLFW_PRESS) {

		int tile_x = (int)(mouse_pos_x / GRID_CELL_WIDTH_PX);
		int tile_y = (int)(mouse_pos_y / GRID_CELL_HEIGHT_PX);

		//std::cout << "mouse position: " << mouse_pos_x << ", " << mouse_pos_y << std::endl;
		//std::cout << "mouse tile position: " << tile_x << ", " << tile_y << std::endl;

		bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;
		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		// TODO A2: left-click adds a tile (or cycles to next tile if already occupied)
		// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		if (button == GLFW_MOUSE_BUTTON_LEFT) {
			// handle button mouse click on UI
			handleMainMenuButtons(action);
			handleLevelButtons(action);
			handlePauseButtons(action);
			handlePauseButton(action);

			if (!renderer->bDebugging)
				return;

			if (game_screen == GAME_SCREEN_ID::PLAYING && SelectedTile != (SELECT_TILE_ID)select_count)
			{
				if (!placingSecondTile)
				{
					std::cout << "spawning" << std::endl;
					if (SelectedTile == (SELECT_TILE_ID::BASE_TILE))
					{
						CreateTile(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX), vec2(0, 0), vec2(0, 0), vec2(0, 0), true, CurrentlyInFuture, -1, false);
					}
					else if (SelectedTile == SELECT_TILE_ID::MOVING_TILE || SelectedTile == SELECT_TILE_ID::END_TILE || SelectedTile == SELECT_TILE_ID::VENT_TILE)
					{
						placingSecondTile = true;
						FirstTilePos = vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX);
					}
					else if (SelectedTile == SELECT_TILE_ID::MOVING_CART)
					{
						SelectedTile = (SELECT_TILE_ID)select_count;
						CreateCart(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX));
					}
					else if (SelectedTile == SELECT_TILE_ID::LIGHT_TILE)
					{
						SelectedTile = (SELECT_TILE_ID)select_count;
						CreateLight(vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX));
					}
				}
				else
				{
					placingSecondTile = false;

					if(SelectedTile == (SELECT_TILE_ID::MOVING_TILE))
					{
						SelectedTile = (SELECT_TILE_ID)select_count;
						CreateTile(FirstTilePos, vec2(0, 0), FirstTilePos, vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX), true, CurrentlyInFuture, -1, true);
					} 
					else if (SelectedTile == SELECT_TILE_ID::END_TILE)
					{
						NextTileWorld = currMap;
						SelectingNextWorld = true;
						SecondTilePos = vec2((tile_x + 0.5f) * GRID_CELL_WIDTH_PX, (tile_y + 0.5f) * GRID_CELL_HEIGHT_PX);
					}
					else if (SelectedTile == SELECT_TILE_ID::VENT_TILE)
					{
						SelectedTile = (SELECT_TILE_ID)select_count;
						int firstTileY = (int)(FirstTilePos.y / GRID_CELL_HEIGHT_PX);
						int firstTileX = (int)(FirstTilePos.x / GRID_CELL_WIDTH_PX);
						int ventLength = 0;
						vec2 tileDir = vec2(0.0f);
						/*if (tile_y == firstTileY)
						{
							ventLength = std::abs(tile_x - firstTileX + 1);

							if (firstTileX < tile_x)
							{
								tileDir.x = -1.0f;
							}
							else
							{
								tileDir.x = 1.0f;
							}
						}
						else*/ 
						if (tile_x == firstTileX)
						{
							ventLength = std::abs(tile_y - firstTileY);

							if (firstTileY < tile_y)
							{
								tileDir.y = -1.0f;
							}
							else
							{
								tileDir.y = 1.0f;
							}
						}
						CreateVent(FirstTilePos, ventLength, tileDir);
					}
					
				}
			}

			// TODO: on the tile-selector screen:
			// - set the selected tile as the drawing_tile
			else if (game_screen == GAME_SCREEN_ID::TILE_SELECTOR)
			{
				auto& SelectableTiles = registry.selectables;
				for (uint i = 0; i < SelectableTiles.components.size(); i++)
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
			if (!renderer->bDebugging)
				return;

			if (game_screen == GAME_SCREEN_ID::PLAYING)
			{
				auto& Tiles = registry.tiles;
				for (uint i = 0; i < Tiles.components.size(); i++)
				{
					Entity& e = Tiles.entities[i];
					Tile& t = registry.tiles.get(e);
					if (registry.positions.has(e))
					{
						Position& p = registry.positions.get(e);

						if (!registry.selectables.has(e) && vec2((int) p.position.x / GRID_CELL_WIDTH_PX, (int)p.position.y / GRID_CELL_HEIGHT_PX) == vec2((tile_x), (tile_y))
							&& CurrentlyInFuture == registry.FutureWorldElements.has(e))
						{
							//std::cout << "removing" << std::endl;
							registry.remove_all_components_of(e);
							return;
						}
					}
				}
				auto& carts = registry.carts;

				for (uint i = 0; i < carts.components.size(); i++)
				{
					Entity& e = carts.entities[i];
					if (registry.positions.has(e))
					{
						Position& p = registry.positions.get(e);

						if (vec2((int)p.position.x / GRID_CELL_WIDTH_PX, (int)p.position.y / GRID_CELL_HEIGHT_PX) == vec2((tile_x), (tile_y)))
						{
							//std::cout << "removing" << std::endl;
							registry.remove_all_components_of(e);
							return;
						}
					}
				}

				auto& vents = registry.vents;

				for (uint i = 0; i < vents.components.size(); i++)
				{
					VentTiles& v = vents.components[i];

					if (vec2((int)v.VentStart.x / GRID_CELL_WIDTH_PX, (int)v.VentStart.y / GRID_CELL_HEIGHT_PX) == vec2((tile_x), (tile_y)))
					{
						Entity& e = vents.entities[i];

						//std::cout << "removing" << std::endl;
						registry.remove_all_components_of(e);
						return;
					}
				}
			}
		}
	}
}