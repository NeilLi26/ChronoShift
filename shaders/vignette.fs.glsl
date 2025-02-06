#version 330

uniform sampler2D screen_texture;
uniform float time;
uniform float darken_screen_factor;
uniform float enableVignette = 0.0f;
uniform float enableShiftEffect = 0.0f;

in vec2 texcoord;

layout(location = 0) out vec4 color;

vec4 vignette(vec4 in_color) 
{
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: HANDLE THE VIGNETTE EFFECT HERE
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	float xDist = (texcoord.x - 0.5f) * (texcoord.x - 0.5f);
	float yDist = (texcoord.y - 0.5f) * (texcoord.y - 0.5f);

	float distInverse = 1.5f * (xDist + yDist);
	color = mix(in_color,  vec4(1.0f, 0.0, 0.0, 1.0f), distInverse * enableVignette);

	return color;
}

vec4 WorldShift(vec4 in_color) 
{
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: HANDLE THE VIGNETTE EFFECT HERE
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	vec2 offsetScale = vec2(0.025, 0.0);
	vec3 color = texture(screen_texture, texcoord).xyz;
	float r =  texture(screen_texture, texcoord - offsetScale * enableShiftEffect).x;
	float g =  texture(screen_texture, texcoord).y;
	float b =  texture(screen_texture, texcoord + offsetScale * enableShiftEffect).z;
	vec4 shifted_color = vec4(r,g,b, 1.0);
	return shifted_color;
}

// darken the screen, i.e., fade to black
vec4 fade_color(vec4 in_color) 
{
	if (darken_screen_factor > 0)
		in_color -= darken_screen_factor * vec4(0.8, 0.8, 0.8, 0);
	return in_color;
}

void main()
{
    vec4 in_color = texture(screen_texture, texcoord);
    color = fade_color(in_color);
	color = WorldShift(color);
}