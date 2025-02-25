#version 330

uniform sampler2D screen_texture;
uniform float vignette_scale;
uniform float enableVignette = 0.0f;
uniform float enableShiftEffect = 0.0f;
uniform vec2 ZoomLocation;
uniform bool StuckInWall = false;

in vec2 texcoord;

layout(location = 0) out vec4 color;

const int indexMatrix4x4[16] = int[](0,  8,  2,  10,
                                     12, 4,  14, 6,
                                     3,  11, 1,  9,
                                     15, 7,  13, 5);

float indexValue() {
    int x = int(mod(gl_FragCoord.x * 0.75, 4));
    int y = int(mod(gl_FragCoord.y * 0.75, 4));
    return indexMatrix4x4[(x + y * 4)] / 16.0;
}

float dither(float color) {
    float closestColor = (color < 0.5) ? 0 : 1;
    float secondClosestColor = 1 - closestColor;
    float d = indexValue();
    float distance = abs(closestColor - color);
    return (distance < d) ? closestColor : secondClosestColor;
}

vec4 vignetteZoomIn(vec4 in_color)
{
	vec2 zoomCenter = (ZoomLocation.xy + 1) / 2.f;
	float xDist = (texcoord.x - zoomCenter.x) * (texcoord.x - zoomCenter.x);
	float yDist = (texcoord.y - zoomCenter.y) * (texcoord.y - zoomCenter.y);

	float distInverse = 3.5f * (xDist + yDist + vignette_scale * (1 / 3.5f));
	color = mix(in_color,  vec4(0.0f, 0.0, 0.0, 0.0f), distInverse * enableVignette);

	return color;
}

// chromatic shift effect for when the world is shifting
vec4 WorldShift(vec4 in_color) 
{
	vec2 offsetScale = vec2(0.025, 0.0);
	float r =  texture(screen_texture, texcoord - offsetScale * enableShiftEffect).x;
	float g =  texture(screen_texture, texcoord).y;
	float b =  texture(screen_texture, texcoord + offsetScale * enableShiftEffect).z;
	vec4 shifted_color = vec4(r,g,b, 1.0);
	return shifted_color;
}

void main()
{
    vec4 in_color = texture(screen_texture, texcoord);
	color = WorldShift(color);
	color = vignetteZoomIn(color);
	color = StuckInWall ? vec4(vec3(dither((color.r + color.g + color.b) / 3.0)), color.a) : color;
}