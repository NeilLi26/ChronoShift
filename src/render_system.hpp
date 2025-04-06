#pragma once

#include <array>
#include <utility>

#include "common.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include <map>
// System responsible for setting up OpenGL and for rendering all the
// visual entities in the game
class RenderSystem {
	/**
	 * The following arrays store the assets the game will use. They are loaded
	 * at initialization and are assumed to not be modified by the render loop.
	 *
	 * Whenever possible, add to these lists instead of creating dynamic state
	 * it is easier to debug and faster to execute for the computer.
	 */
	std::array<GLuint, texture_count> texture_gl_handles;
	std::array<ivec2, texture_count>  texture_dimensions;
	std::array<GLuint, screen_texture_count> background_texture_gl_handles;
	std::array<ivec2, screen_texture_count> background_texture_dimensions;

	// Make sure these paths remain in sync with the associated enumerators.
	// Associated id with .obj path
	const std::vector<std::pair<GEOMETRY_BUFFER_ID, std::string>> mesh_paths = {
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::CHICKEN, mesh_path("chicken.obj"))
		// specify meshes of other assets here
	};

	// Make sure these paths remain in sync with the associated enumerators (see TEXTURE_ASSET_ID).
	const std::array<std::string, texture_count> texture_paths = {
		textures_path("player/Run-Sheet.png"),
		textures_path("player/RunALT-Sheet.png"),
		textures_path("player/Idle-Sheet.png"),
		textures_path("player/IdleALT-Sheet.png"),
		textures_path("player/CharJumpUp-Sheet.png"),
		textures_path("player/ALTCharJumpUp-Sheet.png"),
		textures_path("player/CharJumpFall-Sheet.png"),
		textures_path("player/ALTCharJumpFall-Sheet.png"),
		textures_path("cart/cartPastSheet.png"),
		textures_path("cart/cartFuture.png"),
		textures_path("platforms/movingPlatformNormal.png"),
		textures_path("text/moveInstructionsPast.png"),
		textures_path("text/moveInstructionsFut.png"),
		textures_path("text/shiftInstructionsPast.png"),
		textures_path("text/shiftInstructionsFut.png"),
		textures_path("text/jumpInstructionsPast.png"),
		textures_path("text/jumpInstructionsFut.png"),
		textures_path("text/restartInstructionsPast.png"),
		textures_path("text/restartInstructionsFut.png"),
		textures_path("text/tutorialInstructionsPast.png"),
		textures_path("text/tutorialInstructionsFut.png"),
		textures_path("text/textboxPast.png"),
		textures_path("player/sphereNormalMap.png"),
		textures_path("platforms/MovingPlatformNormalMap.png"),
		textures_path("pause_button.png")
	};

	// Make sure these paths remain in sync with the associated enumerators (see TEXTURE_ASSET_ID).
	const std::array<std::string, screen_texture_count> background_texture_paths = {
		textures_path("effects/crackedGlass.png"),
		textures_path("Backgrounds/W0.png"),
		textures_path("Backgrounds/W0A.png"),
		textures_path("Backgrounds/W1.png"),
		textures_path("Backgrounds/W1A.png"),
		textures_path("Backgrounds/W2.png"),
		textures_path("Backgrounds/W2A.png"),
		textures_path("Backgrounds/W3.png"),
		textures_path("Backgrounds/W3A.png"),
		textures_path("Backgrounds/W4.png"),
		textures_path("Backgrounds/W4A.png"),
		textures_path("Backgrounds/W5.png"),
		textures_path("Backgrounds/W5A.png"),
		textures_path("Backgrounds/W6.png"),
		textures_path("Backgrounds/W6A.png"),
		textures_path("Backgrounds/W7.png"),
		textures_path("Backgrounds/W7A.png"),
		textures_path("Backgrounds/W8.png"),
		textures_path("Backgrounds/W8A.png"),
		textures_path("Backgrounds/W9.png"),
		textures_path("Backgrounds/W9A.png"),
		textures_path("Backgrounds/W10.png"),
		textures_path("Backgrounds/W10A.png"),
		textures_path("Backgrounds/W11.png"),
		textures_path("Backgrounds/W11A.png"),
		textures_path("Backgrounds/W12.png"),
		textures_path("Backgrounds/W12A.png"),
		textures_path("Backgrounds/W13.png"),
		textures_path("Backgrounds/W13A.png"),
		textures_path("Backgrounds/W14.png"),
		textures_path("Backgrounds/W14A.png"),
		textures_path("Backgrounds/W15.png"),
		textures_path("Backgrounds/W15A.png"),
		textures_path("Backgrounds/W16.png"),
		textures_path("Backgrounds/W16A.png"),
		textures_path("Backgrounds/W17.png"),
		textures_path("Backgrounds/W17A.png"),
		textures_path("Backgrounds/W18.png"),
		textures_path("Backgrounds/W18A.png"),
		textures_path("Backgrounds/W19.png"),
		textures_path("Backgrounds/W19A.png"),
		textures_path("Backgrounds/W20.png"),
		textures_path("Backgrounds/W20A.png"),
		textures_path("Backgrounds/W21.png"),
		textures_path("Backgrounds/W21A.png"),
		textures_path("Backgrounds/W22.png"),
		textures_path("Backgrounds/W22.png"),
		textures_path("Backgrounds/W23.png"),
		textures_path("Backgrounds/W23.png")
	};

	std::array<GLuint, effect_count> effects;
	// Make sure these paths remain in sync with the associated enumerators.
	const std::array<std::string, effect_count> effect_paths = {
		shader_path("coloured"),
		shader_path("egg"),
		shader_path("chicken"),
		shader_path("textured"),
		shader_path("vignette"),
		shader_path("particle"),
		shader_path("lightAffected"),
	};

	std::array<GLuint, geometry_count> vertex_buffers;
	std::array<GLuint, geometry_count> index_buffers;
	std::array<Mesh, geometry_count> meshes;

public:
	// Initialize the window
	bool init(GLFWwindow* window);

	template <class T>
	void bindVBOandIBO(GEOMETRY_BUFFER_ID gid, std::vector<T> vertices, std::vector<uint16_t> indices);

	void initializeGlTextures();

	void initializeGlEffects();

	void initializeGlMeshes();

	Mesh& getMesh(GEOMETRY_BUFFER_ID id) { return meshes[(int)id]; };

	void initializeGlGeometryBuffers();

	// Initialize the screen texture used as intermediate render target
	// The draw loop first renders to this texture, then it is used for the vignette shader
	bool initScreenTexture();

	// Destroy resources associated to one or all entities created by the system
	~RenderSystem();

	// Draw all entities
	void draw(GAME_SCREEN_ID game_screen);

	bool InCurrentWorld(bool CurrentlyInFuture, const Entity& entity);

	mat3 createProjectionMatrix();

	Entity get_screen_state_entity() { return screen_state_entity; }
	bool fontInit(const std::string& font_filename, unsigned int font_default_size);

	// particles
	static inline GLfloat* walking_particle_position_size_data;
	static inline GLfloat* walking_particle_color_data;

	static inline GLfloat* vent_particle_position_size_data;
	static inline GLfloat* vent_particle_color_data;

	// lights
	static inline GLfloat* lights_position_data;

	// setting development mode
	const bool bDebugging = false;

	// credits rendering
	bool bRenderingTeamCredits = false;
	bool bRenderingExternalCredits = false;
	bool bCrackedGlass = false;
	bool bShouldRenderRemind = false;

private:
	// Internal drawing functions for each entity type
	void renderText(std::string text, float x, float y, float scale, const glm::vec3& color, const glm::mat4& trans = glm::mat4(1.0f));
	void drawGridLine(Entity entity, const mat3& projection);
	void drawBackground(const mat3& projection, SCREEN_TEXTURE_ASSET_ID screen_texture, bool InFuture);
	void drawTexturedMesh(const RenderRequest& render_request, const Entity& entity, const mat3& projection, bool InFuture);
	void drawParticles(const mat3& projection);
	void drawToScreen(bool bDrawingUI);

	// Window handle
	GLFWwindow* window;

	// Screen texture handles
	GLuint frame_buffer;
	GLuint off_screen_render_buffer_color;
	GLuint off_screen_render_buffer_depth;

	Entity screen_state_entity;
	Entity LightUpEntity;

	// font elements
	std::map<char, Character> m_ftCharacters;
	GLuint m_font_shaderProgram;
	GLuint m_font_VAO;
	GLuint m_font_VBO;

	GLuint vao;
};

bool loadEffectFromFile(const std::string& vs_path, const std::string& fs_path, GLuint& out_program);