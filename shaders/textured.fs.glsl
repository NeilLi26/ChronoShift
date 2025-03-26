#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;
uniform sampler2D normal0;
uniform vec3 fcolor;
uniform float frameOffset;
uniform int currFrame;

// Output color
layout(location = 0) out  vec4 color;
	
void main()
{
	vec4 CurrText = texture(sampler0, vec2((texcoord.x + currFrame) * frameOffset, texcoord.y));
	color = vec4(fcolor * CurrText.rgb, CurrText.a);
}
