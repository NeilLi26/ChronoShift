
#include <SDL.h>
#include <glm/trigonometric.hpp>
#include <iostream>

// internal
#include "render_system.hpp"
#include "tinyECS/registry.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

void RenderSystem::renderText(std::string text, float x, float y, float scale, const glm::vec3& color, const glm::mat4& trans)
{
	glBindVertexArray(m_font_VAO);
	glActiveTexture(GL_TEXTURE0);
	// activate the shader program
	glUseProgram(m_font_shaderProgram);

	// get shader uniforms
	GLint textColor_location =
		glGetUniformLocation(m_font_shaderProgram, "textColor");
	glUniform3f(textColor_location, color.x, color.y, color.z);

	GLint transformLoc =
		glGetUniformLocation(m_font_shaderProgram, "transform");
	glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(trans));

	glBindVertexArray(m_font_VAO);

	// iterate through all characters
	std::string::const_iterator c;
	for (c = text.begin(); c != text.end(); c++)
	{
		Character ch = m_ftCharacters[*c];

		float xpos = x + ch.Bearing.x * scale;
		float ypos = (WINDOW_HEIGHT_PX - y) - (ch.Size.y - ch.Bearing.y) * scale;

		float w = ch.Size.x * scale;
		float h = ch.Size.y * scale;
		// update VBO for each character
		float vertices[6][4] = {
			{ xpos,     ypos + h,   0.0f, 0.0f },
			{ xpos,     ypos,       0.0f, 1.0f },
			{ xpos + w, ypos,       1.0f, 1.0f },

			{ xpos,     ypos + h,   0.0f, 0.0f },
			{ xpos + w, ypos,       1.0f, 1.0f },
			{ xpos + w, ypos + h,   1.0f, 0.0f }
		};

		// render glyph texture over quad
		glBindTexture(GL_TEXTURE_2D, ch.TextureID);
		// std::cout << "binding texture: " << ch.character << " = " << ch.TextureID << std::endl;

		// update content of VBO memory
		glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		// render quad
		glDrawArrays(GL_TRIANGLES, 0, 6);

		// now advance cursors for next glyph (note that advance is number of 1/64 pixels)
		x += (ch.Advance >> 6) * scale; // bitshift by 6 to get value in pixels (2^6 = 64)
	}
	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void RenderSystem::drawGridLine(Entity entity,
								const mat3& projection) {
	glBindVertexArray(vao);

	GridLine& gridLine = registry.gridLines.get(entity);

	// Transformation code, see Rendering and Transformation in the template
	// specification for more info Incrementally updates transformation matrix,
	// thus ORDER IS IMPORTANT
	Transform transform;
	transform.translate(gridLine.start_pos);
	transform.scale(gridLine.end_pos);

	assert(registry.TileRenderRequests.has(entity));
	const RenderRequest& render_request = registry.TileRenderRequests.get(entity);

	const GLuint used_effect_enum = (GLuint)render_request.used_effect;
	assert(used_effect_enum != (GLuint)EFFECT_ASSET_ID::EFFECT_COUNT);
	const GLuint program = (GLuint)effects[used_effect_enum];

	// setting shaders
	glUseProgram(program);
	gl_has_errors();

	assert(render_request.used_geometry != GEOMETRY_BUFFER_ID::GEOMETRY_COUNT);
	const GLuint vbo = vertex_buffers[(GLuint)render_request.used_geometry];
	const GLuint ibo = index_buffers[(GLuint)render_request.used_geometry];

	// Setting vertex and index buffers
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	gl_has_errors();

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();

	if (render_request.used_effect == EFFECT_ASSET_ID::EGG)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		gl_has_errors();

		GLint in_color_loc    = glGetAttribLocation(program, "in_color");
		gl_has_errors();

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
			sizeof(ColoredVertex), (void*)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_color_loc);
		glVertexAttribPointer(in_color_loc, 3, GL_FLOAT, GL_FALSE,
			sizeof(ColoredVertex), (void*)sizeof(vec3));
		gl_has_errors();
	}
	else
	{
		assert(false && "Type of render request not supported");
	}

	// Getting uniform locations for glUniform* calls
	GLint color_uloc = glGetUniformLocation(program, "fcolor");
	const vec3 color = registry.colors.has(entity) ? registry.colors.get(entity) : vec3(1);
	 //CK: std::cout << "line color: " << color.r << ", " << color.g << ", " << color.b << std::endl;
	glUniform3fv(color_uloc, 1, (float*)&color);
	gl_has_errors();

	// Get number of indices from index buffer, which has elements uint16_t
	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	gl_has_errors();

	GLsizei num_indices = size / sizeof(uint16_t);

	GLint currProgram;
	glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
	// Setting uniform values to the currently bound program
	GLuint transform_loc = glGetUniformLocation(currProgram, "transform");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
	gl_has_errors();

	GLuint projection_loc = glGetUniformLocation(currProgram, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
	gl_has_errors();

	// Drawing of num_indices/3 triangles specified in the index buffer
	glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
	gl_has_errors();
}


void RenderSystem::drawBackground(const mat3& projection, SCREEN_TEXTURE_ASSET_ID screen_texture, bool InFuture)
{
	glBindVertexArray(vao);

	// no associated background yet
	if (screen_texture == SCREEN_TEXTURE_ASSET_ID::LEVEL_TEXTURE_COUNT)
		return;

	// setting transform to center of screen
	Transform transform;
	transform.translate(vec2(WINDOW_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2));
	transform.scale(vec2(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX));

	// getting program
	const GLuint program = (GLuint)effects[(GLuint)EFFECT_ASSET_ID::LIGHT_SENSITIVE];

	// Setting shaders
	glUseProgram(program);
	gl_has_errors();

	const GLuint vbo = vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];
	const GLuint ibo = index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];

	// Setting vertex and index buffers
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();

	GLint in_position_loc = glGetAttribLocation(program, "in_position");
	GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
	gl_has_errors();
	assert(in_texcoord_loc >= 0);

	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
		sizeof(TexturedVertex), (void*)0);
	gl_has_errors();

	glEnableVertexAttribArray(in_texcoord_loc);
	glVertexAttribPointer(
		in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex),
		(void*)sizeof(
			vec3)); // note the stride to skip the preceeding vertex position

	
	// Enabling and binding texture to slot 0
	glActiveTexture(GL_TEXTURE0);
	gl_has_errors();

	int Currframe = 0;
	float frameOffset = 1.0f;

	GLuint frameOffset_loc = glGetUniformLocation(program, "frameOffset");
	glUniform1f(frameOffset_loc, frameOffset);
	gl_has_errors();

	GLuint currFrame_loc = glGetUniformLocation(program, "currFrame");
	glUniform1i(currFrame_loc, Currframe);
	gl_has_errors();

	GLuint texture_id =
		background_texture_gl_handles[(GLuint)screen_texture + InFuture];

	// normal maps
	unsigned int usingNormalLoc = glGetUniformLocation(program, "usingNormal");
	glUniform1i(usingNormalLoc, false);
	gl_has_errors();

	unsigned int inFutLoc = glGetUniformLocation(program, "inFut");
	glUniform1i(inFutLoc, InFuture);
	gl_has_errors();

	unsigned int numLightsLoc = glGetUniformLocation(program, "NumLights");
	glUniform1i(numLightsLoc, registry.lights.size());
	gl_has_errors();

	unsigned int LightsLoc = glGetUniformLocation(program, "LightPos");
	glUniform3fv(LightsLoc, registry.lights.size(), lights_position_data);
	gl_has_errors();

	unsigned int ResolutionScaleLoc = glGetUniformLocation(program, "ResolutionScale");
	glUniform1f(ResolutionScaleLoc, WINDOW_SCALE_PX);
	gl_has_errors();

	glBindTexture(GL_TEXTURE_2D, texture_id);

	// binding correct filters for sharper image quality
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	// clamping texture params
	/*glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);*/
	gl_has_errors();

	// Getting uniform locations for glUniform* calls
	GLint color_uloc = glGetUniformLocation(program, "fcolor");
	const vec3 color = vec3(1);
	glUniform3fv(color_uloc, 1, (float*)&color);
	gl_has_errors();

	// Get number of indices from index buffer, which has elements uint16_t
	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	gl_has_errors();

	GLsizei num_indices = size / sizeof(uint16_t);
	// GLsizei num_triangles = num_indices / 3;

	GLint currProgram;
	glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
	// Setting uniform values to the currently bound program
	GLuint transform_loc = glGetUniformLocation(currProgram, "transform");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
	gl_has_errors();

	GLuint projection_loc = glGetUniformLocation(currProgram, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
	gl_has_errors();

	// Drawing of num_indices/3 triangles specified in the index buffer
	glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
	gl_has_errors();
}

void RenderSystem::drawTexturedMesh(const RenderRequest& render_request, const Entity& entity,
									const mat3 &projection, bool InFuture = false)
{
	glBindVertexArray(vao);

	Position & pos = registry.positions.get(entity);
	// Transformation code, see Rendering and Transformation in the template
	// specification for more info Incrementally updates transformation matrix,
	// thus ORDER IS IMPORTANT
	Transform transform;
	transform.translate(pos.position);
	transform.scale(pos.scale);
	transform.rotate(radians(pos.angle));

	const GLuint used_effect_enum = (GLuint)render_request.used_effect;
	assert(used_effect_enum != (GLuint)EFFECT_ASSET_ID::EFFECT_COUNT);
	const GLuint program = (GLuint)effects[used_effect_enum];

	// Setting shaders
	glUseProgram(program);
	gl_has_errors();

	assert(render_request.used_geometry != GEOMETRY_BUFFER_ID::GEOMETRY_COUNT);
	const GLuint vbo = vertex_buffers[(GLuint)render_request.used_geometry];
	const GLuint ibo = index_buffers[(GLuint)render_request.used_geometry];

	// Setting vertex and index buffers
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();

	// texture-mapped entities - use data location as in the vertex buffer
	if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
		gl_has_errors();
		assert(in_texcoord_loc >= 0);

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(TexturedVertex), (void *)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(
			in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex),
			(void *)sizeof(
				vec3)); // note the stride to skip the preceeding vertex position


		GLuint texture_id =
			texture_gl_handles[(GLuint)render_request.used_texture];

		// Get the uniform variables location. You've probably already done that before...
		GLuint TextureLocation = glGetUniformLocation(program, "sampler0");

		// Then bind the uniform samplers to texture units:
		glUseProgram(program);
		glUniform1i(TextureLocation, 0);
		// Enabling and binding texture to slot 0
		glActiveTexture(GL_TEXTURE0);
		gl_has_errors();
		glBindTexture(GL_TEXTURE_2D, texture_id);

		// binding correct filters for sharper image quality
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

		// clamping texture params
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		gl_has_errors();
	}
	else if (render_request.used_effect == EFFECT_ASSET_ID::LIGHT_SENSITIVE)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
		gl_has_errors();
		assert(in_texcoord_loc >= 0);

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
			sizeof(TexturedVertex), (void*)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(
			in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex),
			(void*)sizeof(
				vec3)); // note the stride to skip the preceeding vertex position

		int Currframe = 0;
		float frameOffset = 1.0f;

		if (registry.animations.has(entity))
		{
			auto& anim = registry.animations.get(entity);
			frameOffset = anim.frameOffset;
			Currframe = anim.currFrame;
		}

		bool IsPlayer = registry.players.has(entity);
		bool IsMovingPlatform = registry.movingPlatforms.has(entity);
		unsigned int usingNormalLoc = glGetUniformLocation(program, "usingNormal");
		glUniform1i(usingNormalLoc, IsPlayer || IsMovingPlatform);
		gl_has_errors();

		unsigned int inFutLoc = glGetUniformLocation(program, "inFut");
		glUniform1i(inFutLoc, InFuture);
		gl_has_errors();

		unsigned int flippedNormalLoc = glGetUniformLocation(program, "flippedNormal");
		glUniform1f(flippedNormalLoc, pos.scale.x > 0.0f ? 1.0f : -1.0f);
		gl_has_errors();

		GLuint frameOffset_loc = glGetUniformLocation(program, "frameOffset");
		glUniform1f(frameOffset_loc, frameOffset);
		gl_has_errors();

		// which normal type is being used
		unsigned int bIsSphereNormalLoc = glGetUniformLocation(program, "bIsSphereNormal");
		glUniform1i(bIsSphereNormalLoc, IsPlayer);
		gl_has_errors();

		// lights
		unsigned int numLightsLoc = glGetUniformLocation(program, "NumLights");
		glUniform1i(numLightsLoc, registry.lights.size());
		gl_has_errors();

		unsigned int LightsLoc = glGetUniformLocation(program, "LightPos");
		glUniform3fv(LightsLoc, registry.lights.size(), lights_position_data);
		gl_has_errors();

		unsigned int ResolutionScaleLoc = glGetUniformLocation(program, "ResolutionScale");
		glUniform1f(ResolutionScaleLoc, WINDOW_SCALE_PX);
		gl_has_errors();

		GLuint currFrame_loc = glGetUniformLocation(program, "currFrame");
		glUniform1i(currFrame_loc, Currframe);
		gl_has_errors();

		GLuint texture_id =
			texture_gl_handles[(GLuint)render_request.used_texture];

		// Get the uniform variables location. You've probably already done that before...
		GLuint TextureLocation = glGetUniformLocation(program, "sampler0");
		GLuint normalLocation = glGetUniformLocation(program, "normal0");

		// Then bind the uniform samplers to texture units:
		glUseProgram(program);
		glUniform1i(TextureLocation, 0);
		glUniform1i(normalLocation, 1);
		// Enabling and binding texture to slot 0
		glActiveTexture(GL_TEXTURE0);
		gl_has_errors();
		glBindTexture(GL_TEXTURE_2D, texture_id);

		// binding correct filters for sharper image quality
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

		glActiveTexture(GL_TEXTURE0 + 1);
		gl_has_errors();
		GLuint normal_texture_id = IsPlayer ?
			texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::SphereNormal] : texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::MovingPlatformNormal];
		glBindTexture(GL_TEXTURE_2D, normal_texture_id);

		// binding correct filters for sharper image quality
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		// clamping texture params
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		gl_has_errors();
	}
	// .obj entities
	else if (render_request.used_effect == EFFECT_ASSET_ID::CHICKEN || render_request.used_effect == EFFECT_ASSET_ID::EGG)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_color_loc = glGetAttribLocation(program, "in_color");
		gl_has_errors();

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(ColoredVertex), (void *)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_color_loc);
		glVertexAttribPointer(in_color_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(ColoredVertex), (void *)sizeof(vec3));
		gl_has_errors();
	}
	else
	{
		assert(false && "Type of render request not supported");
	}
	// Getting uniform locations for glUniform* calls
	GLint color_uloc = glGetUniformLocation(program, "fcolor");
	const vec3 color = registry.colors.has(entity) ? registry.colors.get(entity) : vec3(1);
	glUniform3fv(color_uloc, 1, (float *)&color);
	gl_has_errors();

	// Get number of indices from index buffer, which has elements uint16_t
	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	gl_has_errors();

	GLsizei num_indices = size / sizeof(uint16_t);
	// GLsizei num_triangles = num_indices / 3;

	GLint currProgram;
	glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
	// Setting uniform values to the currently bound program
	GLuint transform_loc = glGetUniformLocation(currProgram, "transform");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float *)&transform.mat);
	gl_has_errors();

	GLuint projection_loc = glGetUniformLocation(currProgram, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float *)&projection);
	gl_has_errors();

	// Drawing of num_indices/3 triangles specified in the index buffer
	glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
	gl_has_errors();

	glBindTexture(GL_TEXTURE_2D, 0);
}

void RenderSystem::drawParticles(const mat3& projection)
{
	glBindVertexArray(vao);

	GEOMETRY_BUFFER_ID particle_shape_id = GEOMETRY_BUFFER_ID::SPRITE;
	GEOMETRY_BUFFER_ID particle_pos_size_id = GEOMETRY_BUFFER_ID::PARTICLE_POS_SIZE;
	GEOMETRY_BUFFER_ID particle_color_id = GEOMETRY_BUFFER_ID::PARTICLE_COLOR;


	bool bIsInFut = registry.GlobalWorldCheck.components[0].InFuture;

	int ParticlesCount = 0;
	if (bIsInFut)
	{
		ParticlesCount = registry.particles.size();

		// Buffer sub data
		glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)particle_pos_size_id]);
		glBufferData(GL_ARRAY_BUFFER, MaxParticles * 4 * sizeof(GLfloat), walking_particle_position_size_data, GL_STREAM_DRAW); // Buffer orphaning, a common way to improve streaming perf. See above link for details.
		glBufferSubData(GL_ARRAY_BUFFER, 0, ParticlesCount * 4 * sizeof(GLfloat), walking_particle_position_size_data);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		gl_has_errors();

		glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)particle_color_id]);
		glBufferData(GL_ARRAY_BUFFER, MaxParticles * 4 * sizeof(GLfloat), walking_particle_color_data, GL_STREAM_DRAW); // Buffer orphaning, a common way to improve streaming perf. See above link for details.
		glBufferSubData(GL_ARRAY_BUFFER, 0, ParticlesCount * 4 * sizeof(GLfloat), walking_particle_color_data);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		gl_has_errors();
	}
	else
	{
		ParticlesCount = registry.ventParticles.size();

		// Buffer sub data
		glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)particle_pos_size_id]);
		glBufferData(GL_ARRAY_BUFFER, MaxParticles * 4 * sizeof(GLfloat), vent_particle_position_size_data, GL_STREAM_DRAW); // Buffer orphaning, a common way to improve streaming perf. See above link for details.
		glBufferSubData(GL_ARRAY_BUFFER, 0, ParticlesCount * 4 * sizeof(GLfloat), vent_particle_position_size_data);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		gl_has_errors();

		glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)particle_color_id]);
		glBufferData(GL_ARRAY_BUFFER, MaxParticles * 4 * sizeof(GLfloat), vent_particle_color_data, GL_STREAM_DRAW); // Buffer orphaning, a common way to improve streaming perf. See above link for details.
		glBufferSubData(GL_ARRAY_BUFFER, 0, ParticlesCount * 4 * sizeof(GLfloat), vent_particle_color_data);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		gl_has_errors();
	}
	

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// using particle shader
	const GLuint program = (GLuint)effects[(GLuint)EFFECT_ASSET_ID::PARTICLES];
	glUseProgram(program);
	gl_has_errors();
	const GLuint ibo = index_buffers[(GLuint)particle_shape_id];
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();

	// setting up uniforms
	Transform transform;

	GLuint transform_loc = glGetUniformLocation(program, "transform");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
	gl_has_errors();

	// using current program
	GLuint projection_loc = glGetUniformLocation(program, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
	gl_has_errors();

	// 1rst attribute buffer : vertices
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)particle_shape_id]);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
		sizeof(TexturedVertex), (void*)0);
	glVertexAttribDivisor(0, 0);

	gl_has_errors();

	// 2nd attribute buffer : positions of particles' centers
	glEnableVertexAttribArray(1);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)particle_pos_size_id]);
	glVertexAttribPointer(
		1, // a_size_position
		4, // size : x + y + z + size => 4
		GL_FLOAT, // type
		GL_FALSE, // normalized?
		0, // stride
		(void*)0 // array buffer offset
	);
	glVertexAttribDivisor(1, 1);
	gl_has_errors();

	// 3rd attribute buffer : particles' colors
	glEnableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)particle_color_id]);
	glVertexAttribPointer(
		2, // aColor
		4, // size : r + g + b + a => 4
		GL_FLOAT, // type
		GL_FALSE, // normalized
		0, // stride
		(void*)0 // array buffer offset
	);
	glVertexAttribDivisor(2, 1);
	gl_has_errors();

	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	gl_has_errors();

	GLsizei num_indices = size / sizeof(uint16_t);

	glDrawElementsInstanced(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr, ParticlesCount);
	glDisableVertexAttribArray(0);
	glDisableVertexAttribArray(1);
	glDisableVertexAttribArray(2);
	glVertexAttribDivisor(0, 0);
	glVertexAttribDivisor(1, 0);
	glVertexAttribDivisor(2, 0);

	gl_has_errors();
}

// first draw to an intermediate texture,
// apply the "vignette" texture, when requested
// then draw the intermediate texture
void RenderSystem::drawToScreen(bool bDrawingUI)
{
	glBindVertexArray(vao);

	// Setting shaders
	// get the vignette texture, sprite mesh, and program
	glUseProgram(effects[(GLuint)EFFECT_ASSET_ID::VIGNETTE]);
	gl_has_errors();

	// Clearing backbuffer
	int w, h;
	glfwGetFramebufferSize(window, &w, &h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, w, h);
	glDepthRange(0, 10);
	glClearColor(1.f, 0, 0, 1.0);
	glClearDepth(1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gl_has_errors();
	// Enabling alpha channel for textures
	glDisable(GL_BLEND);
	// glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST);

	// Draw the screen texture on the quad geometry
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]);
	glBindBuffer(
		GL_ELEMENT_ARRAY_BUFFER,
		index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]); // Note, GL_ELEMENT_ARRAY_BUFFER associates
																	 // indices to the bound GL_ARRAY_BUFFER
	gl_has_errors();

	// add the "vignette" effect
	const GLuint vignette_program = effects[(GLuint)EFFECT_ASSET_ID::VIGNETTE];

	// set clock
	GLuint zoom_location_uloc       = glGetUniformLocation(vignette_program, "ZoomLocation");
	GLuint vignette_scale_uloc = glGetUniformLocation(vignette_program, "vignette_scale");
	gl_has_errors();

	ScreenState& screen = registry.screenStates.get(screen_state_entity);

	glUniform2fv(zoom_location_uloc, 1, (float*)&screen.vignetteCenter);
	
	// std::cout << "screen.darken_screen_factor: " << screen.darken_screen_factor << " entity id: " << screen_state_entity << std::endl;
	glUniform1f(vignette_scale_uloc, screen.vignetteScale);
	gl_has_errors();

	unsigned int VignetteEnabledLoc = glGetUniformLocation(vignette_program, "enableVignette");
	glUniform1f(VignetteEnabledLoc, registry.lightUps.components[0].LightupAmount && !bDrawingUI);
	//glUniform1f(VignetteEnabledLoc, 0.0f);
	gl_has_errors();

	unsigned int StuckInWallLoc = glGetUniformLocation(vignette_program, "StuckInWall");
	glUniform1i(StuckInWallLoc, screen.stuckInWall && !bDrawingUI);
	gl_has_errors();
	
	unsigned int ShiftEffectEnabledLoc = glGetUniformLocation(vignette_program, "enableShiftEffect");
	glUniform1f(ShiftEffectEnabledLoc, bDrawingUI ? 0.0f : screen.shiftamount);
	gl_has_errors();

	// Set the vertex position and vertex texture coordinates (both stored in the
	// same VBO)
	GLint in_position_loc = glGetAttribLocation(vignette_program, "in_position");
	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void *)0);
	gl_has_errors();

	// Bind our texture in Texture Unit 0
	glActiveTexture(GL_TEXTURE0);

	glBindTexture(GL_TEXTURE_2D, off_screen_render_buffer_color);
	gl_has_errors();
	// binding correct filters for sharper image quality
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	// clamping texture params
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	// Draw
	glDrawElements(
		GL_TRIANGLES, 3, GL_UNSIGNED_SHORT,
		nullptr); // one triangle = 3 vertices; nullptr indicates that there is
				  // no offset from the bound index buffer
	gl_has_errors();
}

// Render our game world
// http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-14-render-to-texture/
void RenderSystem::draw(GAME_SCREEN_ID game_screen)
{
	// Getting size of window
	int w, h;
	glfwGetFramebufferSize(window, &w, &h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays

	// First render to the custom framebuffer
	glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
	gl_has_errors();

	// clear backbuffer
	glViewport(0, 0, w, h);
	glDepthRange(0.00001, 10);

	// white background
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

	// dark blue background for UI
	if (game_screen == GAME_SCREEN_ID::LEVEL_SELECTOR || game_screen == GAME_SCREEN_ID::MAIN_MENU || game_screen == GAME_SCREEN_ID::PAUSE_MENU) {
		glClearColor((32.0f / 255.0f), (0.0f / 255.0f), (71.0f / 255.0f), 1.0f);
	}

	glClearDepth(10.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST); // native OpenGL does not work with a depth buffer
	// and alpha blending, one would have to sort
	// sprites back to front
	gl_has_errors();

	mat3 projection_2D = createProjectionMatrix();

	bool CurrentlyInFuture = registry.GlobalWorldCheck.components[0].InFuture;

	ComponentContainer<RenderRequest>& TileRenders = registry.TileRenderRequests;

	// getting screen
	ScreenState& screen = registry.screenStates.get(screen_state_entity);
	bool bDrawingUI = true;

	if (game_screen == GAME_SCREEN_ID::MAIN_MENU) {
		// game title
		renderText("CHRONOSHIFT", WINDOW_WIDTH_PX / 8.5, 200.f, 1.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));

		// buttons
		ComponentContainer<RenderRequest>& button_renders = registry.MainMenuButtonRenderRequests;
		for (int i = 0; i < button_renders.size(); i++) {
			const Entity& button_entity = button_renders.entities[i];
			MainMenuButton& button = registry.mainMenuButtons.get(button_entity);

			// only render buttons and not selectable tiles
			if (registry.positions.has(button_entity) && !registry.selectables.has(button_entity) && !registry.levelSelectButtons.has(button_entity)) {

				if (button.text == "Start") {
					float text_x_pos = button.position.x - GRID_CELL_WIDTH_PX * 0.9f;
					float text_y_pos = button.position.y + GRID_CELL_HEIGHT_PX * 0.27f;

					drawTexturedMesh(button_renders.components[i], button_entity, projection_2D);
					renderText(button.text, text_x_pos, text_y_pos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}
				else if (button.text == "Resume") {
					float text_x_pos = button.position.x - GRID_CELL_WIDTH_PX * 1.25f;
					float text_y_pos = button.position.y + GRID_CELL_HEIGHT_PX * 0.27f;

					drawTexturedMesh(button_renders.components[i], button_entity, projection_2D);
					renderText(button.text, text_x_pos, text_y_pos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}
				else if (button.text == "Level Select") {
					float text_x_pos = button.position.x - GRID_CELL_WIDTH_PX * 2.3f;
					float text_y_pos = button.position.y + GRID_CELL_HEIGHT_PX * 0.27f;

					drawTexturedMesh(button_renders.components[i], button_entity, projection_2D);
					renderText(button.text, text_x_pos, text_y_pos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}
				else {
					float text_x_pos = button.position.x - GRID_CELL_WIDTH_PX * 0.6f;
					float text_y_pos = button.position.y + GRID_CELL_HEIGHT_PX * 0.27f;

					drawTexturedMesh(button_renders.components[i], button_entity, projection_2D);
					renderText(button.text, text_x_pos, text_y_pos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}
			}
		}
	} else if (game_screen == GAME_SCREEN_ID::LEVEL_SELECTOR) {
		// M3: level select screen
		renderText("LEVEL SELECT", WINDOW_WIDTH_PX / 10, 200.f, 1.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
		ComponentContainer<RenderRequest>& buttonRenders = registry.LevelButtonRenderRequests;
		for (int i = 0; i < buttonRenders.size(); i++)
		{
			const Entity& entity = buttonRenders.entities[i];
			auto& buttonComponent = registry.levelSelectButtons.get(entity);
			if (registry.positions.has(entity) && !registry.selectables.has(entity)) {
				drawTexturedMesh(buttonRenders.components[i], entity, projection_2D);
				if (buttonComponent.levelNum == -1) {
					float textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 1.20f;
					float textYPos = buttonComponent.position.y + GRID_CELL_HEIGHT_PX * 0.27f;
					renderText("Back", textXPos, textYPos, 0.9f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
					continue;
				}

				float textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 0.20f;
				float textYPos = buttonComponent.position.y + GRID_CELL_HEIGHT_PX * 0.27f;
				if (buttonComponent.levelNum >= 10) {
					textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 0.4f;
				}

				if (buttonComponent.levelNum == 11) {
					textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 0.3f;
				}
				if (buttonComponent.levelNum == 1) {
					textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 0.1f;
				}
				renderText(std::to_string(buttonComponent.levelNum), textXPos, textYPos, 0.70f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			}
		}
	}
	else if (game_screen == GAME_SCREEN_ID::PAUSE_MENU) {
		renderText("PAUSED", WINDOW_WIDTH_PX / 3.5f, 200.f, 1.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));

		ComponentContainer<RenderRequest>& buttonRenders = registry.PauseMenuRenderRequests;
		for (int i = 0; i < buttonRenders.size(); i++)
		{
			const Entity& entity = buttonRenders.entities[i];
			auto& buttonComponent = registry.pauseMenuButtons.get(entity);
			float textYPos = buttonComponent.position.y + GRID_CELL_HEIGHT_PX * 0.27f;

			if (registry.positions.has(entity) && !registry.selectables.has(entity)) {
				drawTexturedMesh(buttonRenders.components[i], entity, projection_2D);
				if (buttonComponent.text == "Resume") {
					float textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 1.20f;
					renderText(buttonComponent.text, textXPos, textYPos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}
				else if (buttonComponent.text == "Restart") {
					float textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 1.20f;
					renderText(buttonComponent.text, textXPos, textYPos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}
				else if (buttonComponent.text == "Main Menu") {
					float textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 1.7f;
					renderText(buttonComponent.text, textXPos, textYPos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}
				else {
					// buttonComponent.text == "Level Select"
					float textXPos = buttonComponent.position.x - GRID_CELL_WIDTH_PX * 2.3f;
					renderText(buttonComponent.text, textXPos, textYPos, 0.6f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
				}

			}
		}
		renderText("Return to Main Menu to save", WINDOW_WIDTH_PX / 3.0f, WINDOW_HEIGHT_PX - 50.0f, 0.3f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
	} else {
		bDrawingUI = false;
		// drawing background
		if (screen.screenTexture != SCREEN_TEXTURE_ASSET_ID::LEVEL_TEXTURE_COUNT && (!bDebugging || true) && game_screen != GAME_SCREEN_ID::TILE_SELECTOR)
		{
			drawBackground(projection_2D, screen.screenTexture, CurrentlyInFuture);

			if (!CurrentlyInFuture)
			{
				auto& movingPlatforms = registry.movingPlatforms;
				for (int i = 0; i < movingPlatforms.size(); i++)
				{
					Entity& curr = movingPlatforms.entities[i];
					drawTexturedMesh(TileRenders.get(curr), curr, projection_2D);
				}
			}
		}
		else
		{
			for (int i = 0; i < TileRenders.size(); i++)
			{
				const Entity& entity = TileRenders.entities[i];

				if (InCurrentWorld(CurrentlyInFuture, entity))
				{
					if (game_screen == GAME_SCREEN_ID::PLAYING || game_screen == GAME_SCREEN_ID::READABLE_DISPLAY
						&& registry.positions.has(entity)
						&& !registry.selectables.has(entity)) {
						drawTexturedMesh(TileRenders.components[i], entity, projection_2D);
					}
				}
				else if ((game_screen == GAME_SCREEN_ID::TILE_SELECTOR)
					&& registry.positions.has(entity)
					&& registry.selectables.has(entity)) {
					drawTexturedMesh(TileRenders.components[i], entity, projection_2D);
				}
				else if (registry.gridLines.has(entity))
				{
					drawGridLine(entity, projection_2D);
				}
			}
		}

		// carts
		ComponentContainer<RenderRequest>& CartRenders = registry.CartRenderRequests;
		for (int i = 0; i < CartRenders.size(); i++)
		{
			const Entity& entity = CartRenders.entities[i];

			// TODO: if current world is future, draw it at future position
			// else draw it at currentPosition
			if (registry.positions.has(entity) && !registry.selectables.has(entity)) {
				drawTexturedMesh(CartRenders.components[i], entity, projection_2D, CurrentlyInFuture);
			}
		}

		auto& readables = registry.readables;
		// rendering readable interaction
		for (int i = 0; i < readables.size(); i++)
		{
			auto& readable = readables.components[i];
			if ((game_screen == GAME_SCREEN_ID::PLAYING || game_screen == GAME_SCREEN_ID::READABLE_DISPLAY)
				&& readables.components[i].bPlayerOn) {
				renderText("E", readable.pos.x - 0.12 * GRID_CELL_WIDTH_PX, readable.pos.y - 0.3 * GRID_CELL_HEIGHT_PX, 0.5f, vec3(255.0f, 255.0f, 51.0f) / 255.0f);
			}
		}

		// text images
		ComponentContainer<RenderRequest>& TextImageRenders = registry.TextImageRenderRequests;
		for (int i = 0; i < TextImageRenders.size(); i++)
		{
			const Entity& entity = TextImageRenders.entities[i];

			if (TextImageRenders.get(entity).used_texture == TEXTURE_ASSET_ID::TextboxPast) {
				// do it AFTER player
			} 
			else if (CurrentlyInFuture && registry.FutureWorldElements.has(entity)) {
				drawTexturedMesh(TextImageRenders.components[i], entity, projection_2D);
			}
			else if (!CurrentlyInFuture && registry.PastWorldElements.has(entity)) {
				drawTexturedMesh(TextImageRenders.components[i], entity, projection_2D);
			}
		}

		// draw player after all tile textures
		drawTexturedMesh(registry.PlayerRenderRequests.components[0], registry.PlayerRenderRequests.entities[0], projection_2D, CurrentlyInFuture);

		// draw particles
		drawParticles(projection_2D);

		for (int i = 0; i < TextImageRenders.size(); i++)
		{
			const Entity& entity = TextImageRenders.entities[i];

			if (TextImageRenders.get(entity).used_texture == TEXTURE_ASSET_ID::TextboxPast 
				&& !CurrentlyInFuture && registry.PastWorldElements.has(entity)) {
				drawTexturedMesh(TextImageRenders.components[i], entity, projection_2D);
			}
		}

		screen.vignetteCenter = projection_2D * screen.vignetteCenter;

		// render text calls should happen here
		if (game_screen == GAME_SCREEN_ID::READABLE_DISPLAY) {
			Textbox& textbox = registry.textboxes.components[0];
			for (int i = 0; i < textbox.text.size(); i++) {
				renderText(textbox.text[i], GRID_CELL_WIDTH_PX * 0.5f, GRID_CELL_HEIGHT_PX* (8.5f + 0.5 * i), 0.5f, vec3((105.f / 255.f), (162.f / 255.f), (212.f / 255.f)));
			}
		}
		else if (bRenderingTeamCredits)
		{
			renderText("Shifty Studios", GRID_CELL_WIDTH_PX * 0.75f, GRID_CELL_HEIGHT_PX* (1.5f + 0.5), 1.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Engine: Roger Huang", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (2.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Graphics: Neil Li", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (3.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Level: Tyler Li", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (4.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("UI and Gameplay:", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (5.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Rosy Jiang", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (6.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Raifah Rahman", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (7.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Press Enter", GRID_CELL_WIDTH_PX * 9.0f, GRID_CELL_HEIGHT_PX* (6.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("to Continue", GRID_CELL_WIDTH_PX * 9.0f, GRID_CELL_HEIGHT_PX* (7.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
		}
		else if (bRenderingExternalCredits)
		{
			renderText("Special Thanks", GRID_CELL_WIDTH_PX * 0.5f, GRID_CELL_HEIGHT_PX* (1.5f + 0.5), 1.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Main Artist: David Gu", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (2.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("TA/Producer: Aiden Kerr", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (3.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Tilemap: CraftPix.net", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (4.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Sound: Freesound.org", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (5.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Normal Map:", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (6.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("NormalMap-Online", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (7.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Shatter Texture:", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (8.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("CleanPNG.com", GRID_CELL_WIDTH_PX * 1.0f, GRID_CELL_HEIGHT_PX* (9.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Press Enter", GRID_CELL_WIDTH_PX * 9.0f, GRID_CELL_HEIGHT_PX* (5.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("to Play Again", GRID_CELL_WIDTH_PX * 9.0f, GRID_CELL_HEIGHT_PX* (6.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Press Escape", GRID_CELL_WIDTH_PX * 9.0f, GRID_CELL_HEIGHT_PX* (7.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("to Leave", GRID_CELL_WIDTH_PX * 9.0f, GRID_CELL_HEIGHT_PX* (8.5f + 0.5), 0.5f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
		}
		if (!bRenderingTeamCredits && !bRenderingExternalCredits) {
			// render pause button
			ComponentContainer<RenderRequest> pauseButtonRenders = registry.PauseButtonRenderRequests;
			for (int i = 0; i < pauseButtonRenders.size(); i++)
			{
				const Entity& entity = pauseButtonRenders.entities[i];
				drawTexturedMesh(pauseButtonRenders.components[i], entity, projection_2D);
				auto& buttonComponent = registry.pauseButtons.get(entity);
			}
		}

		if (bShouldRenderRemind)
		{
			renderText("Press R to Restart", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (4.5f + 0.5), 1.0f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
			renderText("Level if Stuck", GRID_CELL_WIDTH_PX * 1.5f, GRID_CELL_HEIGHT_PX* (5.5f + 0.5), 1.0f, vec3((85.f / 255.f), (132.f / 255.f), (172.f / 255.f)));
		}
	}
	// draw framebuffer to screen
	// adding "vignette" effect when applied
	if (bCrackedGlass)
	{
		drawBackground(projection_2D, SCREEN_TEXTURE_ASSET_ID::Cracked_Glass, false);
		//screen.shiftamount = 2.0f;
	}
	drawToScreen(bDrawingUI);

	// flicker-free display with a double buffer
	glfwSwapBuffers(window);
	gl_has_errors();
}

bool RenderSystem::InCurrentWorld(bool CurrentlyInFuture, const Entity& entity)
{
	return (!CurrentlyInFuture && registry.PastWorldElements.has(entity)) || (CurrentlyInFuture && registry.FutureWorldElements.has(entity));
}

mat3 RenderSystem::createProjectionMatrix()
{
	// fake projection matrix, scaled to window coordinates
	float left   = 0.f;
	float top    = 0.f;
	float right  = (float) WINDOW_WIDTH_PX;
	float bottom = (float) WINDOW_HEIGHT_PX;

	float sx = 2.f / (right - left);
	float sy = 2.f / (top - bottom);
	float tx = -(right + left) / (right - left);
	float ty = -(top + bottom) / (top - bottom);

	return {
		{ sx, 0.f, 0.f},
		{0.f,  sy, 0.f},
		{ tx,  ty, 1.f}
	};
}