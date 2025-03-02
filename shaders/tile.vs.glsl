#version 330 core
layout (location = 0) in vec3 in_vertex;
layout (location = 1) in vec2 in_texcoord;
layout (location = 2) in vec4 a_position_size;
layout (location = 3) in vec3 tile_map_data;

out vec2 texcoord;
out vec3 tileMapData; // column, row, world

// Application data
uniform mat3 projection;
uniform mat3 transform;

void main()
{
    texcoord = in_texcoord;
    tileMapData = tile_map_data;

    // getting per tile position
    vec3 tileCenter = a_position_size.xyz;
    mat3 Translate;
    Translate[0] = vec3(1.0, 0.0, 0.0);
    Translate[1] = vec3(0.0, 1.0, 0.0);
    Translate[2] = vec3(tileCenter.x, tileCenter.y, 1.0);

    // setting particle size
    float tileSize = a_position_size.w;
    mat3 Scale;
    Scale[0] = vec3(tileSize, 0.0, 0.0);
    Scale[1] = vec3(0.0, tileSize, 0.0);
    Scale[2] = vec3(0.0, 0.0, 1.0);

    // calculate net transform
    mat3 PerTileTransform = transform * Translate;
    PerTileTransform = PerTileTransform * Scale;

    vec3 pos = PerTileTransform * vec3(in_vertex.xy, 1.0);
    pos = projection * vec3(pos.xy, 1.0);
    gl_Position = vec4(pos.xy, in_vertex.z, 1.0);
}