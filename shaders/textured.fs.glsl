#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;
uniform sampler2D normal0;
uniform vec3 fcolor;
uniform float frameOffset;
uniform int currFrame;
uniform bool usingNormal = false;
uniform float flippedNormal;

const float ambientLighting = 0.4f;
const vec3 cameraPos = vec3(0.0f, 0.0f, 2.50f);
const float WidthToHeightRatioSquared = (840.0f/600.0f) * (840.0f/600.0f);
//const vec4 LightColor = vec4(1.0f, 0.0f, 0.0f, 1.0f);
//const vec4 LightColor = vec4(1.0f);
const vec4 LightColor = vec4(171.0f, 242.0f, 255.0f, 255.0f) / 255.0f;
const vec2 Resolution = vec2(840.0f, 600.0f) * 1.5f;

// Output color
layout(location = 0) out  vec4 color;
vec3 CalculateNormalIntensity()
{
//	vec3 normal = normalize(texture(normal0, texcoord).xyz * 2.0f - 1.0f);
	vec3 normal = normalize(texture(normal0, vec2(texcoord.x * 2.0f - 0.5f, texcoord.y * 2.0f - 1.0f)).xyz * 2.0f - 1.0f);
	normal.x *= flippedNormal * Resolution.x / Resolution.y;
	// light data
	vec3 lightPos = vec3(0.5f, 0.2f, 0.5f);
	vec3 lightVec = vec3(lightPos.xy - (gl_FragCoord.xy / Resolution.xy), lightPos.z);

	// normalizing to aspect ratio
	lightVec.x *= WidthToHeightRatioSquared;

	// distance based strenght
	float dist = length(lightVec);
	// normalized lighting
	vec3 normalizedLightDirection = normalize(lightVec);

	vec3 diffuse = (LightColor.rgb * LightColor.a) * max(dot(normal, normalizedLightDirection), 0.0);

	// attenuation/fall-off/intensity
	float atten = 1.0f / (dist * dist + 0.8f * dist + 0.3f);

	return ambientLighting + diffuse * atten;
}

void main()
{
	vec4 CurrText = texture(sampler0, vec2((texcoord.x + currFrame) * frameOffset, texcoord.y));
	vec3 NormalIntensity = usingNormal ? CalculateNormalIntensity() : vec3(1.0f);
	vec3 FinalColor = CurrText.rgb * NormalIntensity;
	color = vec4(fcolor * FinalColor, CurrText.a);
//	vec4 CurrText = texture(sampler0, vec2((texcoord.x + currFrame) * frameOffset, texcoord.y));
//	vec3 normal = normalize(texture(normal0, vec2(texcoord.x * 2.0f - 0.5f, texcoord.y * 2.0f - 1.0f)).xyz);
//
//	color = vec4(normal, CurrText.a);
}
