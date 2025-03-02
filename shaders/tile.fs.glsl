#version 330 core  
in vec2 texcoord;
in vec3 tileMapData; // column, row, world

layout(location = 0) out  vec4 color;

uniform sampler2D sampler0;
uniform vec2 tileOffset;

void main()
{
    color = texture(sampler0, vec2((texcoord.x + tileMapData.x) * tileOffset.x, (2 * (texcoord.y + tileMapData.y) + tileMapData.z) * tileOffset.y));
}  