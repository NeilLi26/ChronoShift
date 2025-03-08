#version 330

uniform sampler2D screen_texture;
uniform float vignette_scale;
uniform float enableVignette = 0.0f;
uniform float enableShiftEffect = 0.0f;
uniform vec2 ZoomLocation;
uniform bool StuckInWall = false;

in vec2 texcoord;

layout(location = 0) out vec4 color;

const int indexMatrix8[64] = int[](0,  32, 8,  40, 2,  34, 10, 42,
                                     48, 16, 56, 24, 50, 18, 58, 26,
                                     12, 44, 4,  36, 14, 46, 6,  38,
                                     60, 28, 52, 20, 62, 30, 54, 22,
                                     3,  35, 11, 43, 1,  33, 9,  41,
                                     51, 19, 59, 27, 49, 17, 57, 25,
                                     15, 47, 7,  39, 13, 45, 5,  37,
                                     63, 31, 55, 23, 61, 29, 53, 21);
const float WidthToHeightRatioSquared = (840.0f/600.0f) * (840.0f/600.0f);

float indexValue() {
    int x = int(mod(gl_FragCoord.x, 8));
    int y = int(mod(gl_FragCoord.y, 8));
    return indexMatrix8[(x + y * 8)] / 64.0;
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
	float xDist = WidthToHeightRatioSquared * (texcoord.x - zoomCenter.x) * (texcoord.x - zoomCenter.x);
	float yDist = (texcoord.y - zoomCenter.y) * (texcoord.y - zoomCenter.y);

    // clamping max brightness
	float distInverse = 3.5f * (xDist + yDist + vignette_scale * (1 / 3.5f));
    float r = min(mix(in_color.r, 0.0f, distInverse * enableVignette), in_color.r);
    float g = min(mix(in_color.g, 0.0f, distInverse * enableVignette), in_color.g);
    float b = min(mix(in_color.b, 0.0f, distInverse * enableVignette), in_color.b);
    float a = mix(in_color.a, 0.0f, distInverse * enableVignette);

	return vec4(r,g,b,a);
}

// chromatic shift effect for when the world is shifting
vec4 WorldShift(vec4 in_color) 
{
	vec2 offsetScale = vec2(0.025, 0.0);
    // getting color from neighboring pixels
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