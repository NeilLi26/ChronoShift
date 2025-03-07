#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;
uniform sampler2D normal0;
uniform vec3 fcolor;
uniform float frameOffset;
uniform int currFrame;

const float ambientLighting = 0.1f;

// Output color
layout(location = 0) out  vec4 color;

float CalculateDiffuse()
{
	vec3 normal = normalize(texture(normal0, texcoord).xyz * 2.0f - 1.0f);
	vec3 lightDirection = normalize(vec3(0,0,0));
	return max(dot(normal, lightDirection), 0.0f);
}

void main()
{
	color = vec4(fcolor, 1.0) * texture(sampler0, vec2((texcoord.x + currFrame) * frameOffset, texcoord.y));
}
