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
uniform bool inFut = false;
uniform float flippedNormal;

// ambient lighting in both worlds
const float ambientLightingPast = 0.3f;
// atten in both worlsd
const vec3 pastWorldAttenWeights = vec3(4.0f, 0.5f, 0.5f);
const vec3 cameraPos = vec3(0.0f, 0.0f, 2.50f);
const float WidthToHeightRatioSquared = (840.0f/600.0f);
const float HeightToWidthRatio = 1.0f/(840.0f/600.0f);
//const vec4 LightColor = vec4(1.0f, 0.0f, 0.0f, 1.0f);
//const vec4 LightColor = vec4(1.0f);
const vec4 LightColor = vec4(171.0f, 242.0f, 255.0f, 255.0f) / 255.0f;
const vec2 Resolution = vec2(840.0f, 600.0f);

// multiple lights
uniform vec3 LightPos[10];
uniform int NumLights;
uniform float ResolutionScale;
uniform bool bIsSphereNormal;

// Output color
layout(location = 0) out  vec4 color;

vec3 CalculateNormalIntensity()
{
	vec3 normal = bIsSphereNormal ? normalize(texture(normal0, vec2(texcoord.x * 2.0f - 0.5f, texcoord.y * 2.0f - 1.0f)).xyz * 2.0f - 1.0f) : normalize(texture(normal0, vec2(texcoord.x, texcoord.y)).xyz * 2.0f - 1.0f);
	float usingFlippedNormal = bIsSphereNormal? flippedNormal : 1.0f;
	normal.x *= usingFlippedNormal * WidthToHeightRatioSquared;
	vec3 sum = vec3(0.0f);
	vec2 CurrResXY = (Resolution.xy * ResolutionScale);

	for (int i = 0; i < NumLights; i++)
	{
//		 light data
//		vec3 lightPos = vec3(0.5f, 0.2f, 0.5f);
		vec3 lightPos = LightPos[i];
		vec3 lightVec = vec3((lightPos.xy - gl_FragCoord.xy)/ CurrResXY, lightPos.z);

//		 normalizing to aspect ratio
		lightVec.x *= WidthToHeightRatioSquared;

//		 distance based strenght
		float dist = length(lightVec);
		float intensityBoost = 1.0f + 3.0f * exp(-dist * 5.0f);

//		 normalized lighting
		vec3 normalizedLightDirection = normalize(lightVec);

		vec3 diffuse = usingNormal ? (LightColor.rgb * LightColor.a) * max(dot(normal, normalizedLightDirection), 0.0f) * 1.0f : (LightColor.rgb * LightColor.a);

//		 attenuation/fall-off/intensity
		float attenBias = smoothstep(0.0f, 0.5f, dist);  // Gradually reduce attenuation effect
		float atten = mix(1.0f, intensityBoost / (pastWorldAttenWeights.x * dist * dist + pastWorldAttenWeights.y * dist + pastWorldAttenWeights.z), attenBias * 1.2f);
//		float attenToon = floor(atten * 7) / 7;

		sum += diffuse * atten;
	}

	return min(ambientLightingPast + sum, 2.25f);
}
	

void main()
{
	vec4 CurrText = texture(sampler0, vec2((texcoord.x + currFrame) * frameOffset, texcoord.y));
	vec3 NormalIntensity = !inFut ? CalculateNormalIntensity() : vec3(1.0f);
	vec3 FinalColor = CurrText.rgb * NormalIntensity;
	color = vec4(fcolor * FinalColor, CurrText.a);
//	vec4 CurrText = texture(sampler0, vec2((texcoord.x + currFrame) * frameOffset, texcoord.y));
//	vec3 normal = normalize(texture(normal0, vec2(texcoord.x * 2.0f - 0.5f, texcoord.y * 2.0f - 1.0f)).xyz);
//
//	color = vec4(normal, CurrText.a);
}
