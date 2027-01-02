// Description: Standard shader for OmegaEngine.

cbuffer TransformBuffer : register(b0)
{
	matrix World;
	matrix WVP;
	float3 ViewPosition;
}

cbuffer LightBuffer : register(b1)
{
	float3 LightDirection;
	float4 LightAmbient;
	float4 LightDiffuse;
	float4 LightSpecular;
}

cbuffer MaterialBuffer : register(b2)
{
	float4 MaterialAmbient;
	float4 MaterialDiffuse;
	float4 MaterialSpecular;
	float MaterialPower;
}

cbuffer SettingsBuffer : register(b3)
{
	float specularMapWeight : packoffset(c0.x);
	float bumpMapWeight : packoffset(c0.y);
	float normalMapWeight : packoffset(c0.z);
	float aoMapWeight : packoffset(c0.w);
	float brightness : packoffset(c1.x);
	bool useShadow : packoffset(c1.y);
	float depthBias : packoffset(c1.z);
	float localShadowBias : packoffset(c1.w); // in pixels of the map
}

cbuffer ShadowBuffer : register(b4)
{
	matrix WVPLight;
}

// The same as in LightTypes.h
#define MAX_LOCAL_LIGHTS 8
#define SHADOW_ATLAS_SIDE 4
#define SHADOW_MAP_BITS 5

struct PointLight
{
	float3 position;
	float range;
	float4 diffuse;
	float4 specular;
	uint castShadow;
	uint shadowMaps;
	float2 padding;
};

struct SpotLight
{
	float3 position;
	float range;
	float3 direction;
	float innerAngle;
	float outerAngle;
	uint castShadow;
	uint shadowMap;
	float padding;
	float4 diffuse;
	float4 specular;
};

// The counts come first, so that they are zero when nothing is bound
cbuffer LocalLightBuffer : register(b6)
{
	int PointLightCount;
	int SpotLightCount;
	PointLight PointLights[MAX_LOCAL_LIGHTS];
	SpotLight SpotLights[MAX_LOCAL_LIGHTS];
}

// Constant buffer 5, up to 256 bones. It is larger than SDL accepts, so it is a structured buffer (t16 + 5).
StructuredBuffer<matrix> boneTransforms : register(t21);

Texture2D diffuseMap : register(t0);
Texture2D specularMap : register(t1);
Texture2D displacementMap : register(t2);
Texture2D normalMap : register(t3);
Texture2D aoMap : register(t4);
Texture2D depthMap : register(t5);
Texture2D localDepthMaps : register(t6); // an atlas

SamplerState textureSampler : register(s0);

static matrix Identity =
{
    1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 1, 0,
	0, 0, 0, 1
};

matrix GetBoneTransform(int4 indices, float4 weights)
{
    if (length(weights) <= 0.0f)
        return Identity;

    matrix transform;
    transform = boneTransforms[indices[0]] * weights[0];
    transform += boneTransforms[indices[1]] * weights[1];
    transform += boneTransforms[indices[2]] * weights[2];
    transform += boneTransforms[indices[3]] * weights[3];
    return transform;
}

struct VS_INPUT
{
	float3 position : POSITION;
	float3 normal : NORMAL;
	float3 tangent : TANGENT;
	float2 texCoord	: TEXCOORD;
    int4 blendIndices : BLENDINDICES;
    float4 blendWeights : BLENDWEIGHT;
};

struct VS_OUTPUT
{
	float4 position : SV_Position;
	float3 worldNormal : NORMAL;
	float3 worldTangent : TEXCOORD0;
	float3 dirToLight : TEXCOORD1;
	float3 dirToView : TEXCOORD2;
	float2 texCoord	: TEXCOORD3;
	float4 positionNDC : TEXCOORD4;
	float3 worldPosition : TEXCOORD5;
};

VS_OUTPUT VS(VS_INPUT input)
{
	VS_OUTPUT output;

	float displacement = displacementMap.SampleLevel(textureSampler, input.texCoord, 0).x;
	float3 localPosition = input.position + (input.normal * displacement * bumpMapWeight);
	
	// The bones move the vertex only once, because multiplying vectors costs less than multiplying the matrices
	matrix toRoot = GetBoneTransform(input.blendIndices, input.blendWeights);
	float4 rootPosition = mul(float4(localPosition, 1.0f), toRoot);
	float3 worldPosition = mul(rootPosition, World).xyz;
	float3 worldNormal = mul(mul(input.normal, (float3x3) toRoot), (float3x3) World);
	float3 worldTangent = mul(mul(input.tangent, (float3x3) toRoot), (float3x3) World);

	output.position = mul(rootPosition, WVP);
	output.worldNormal = worldNormal;
	output.worldTangent = worldTangent;
	output.dirToLight = -LightDirection;
	output.dirToView = normalize(ViewPosition - worldPosition);
	output.texCoord = input.texCoord;
	output.worldPosition = worldPosition;

	output.positionNDC = 0.0f;
	if (useShadow)
		output.positionNDC = mul(rootPosition, WVPLight);

	return output;
}

// How much of the directional light something blocks, from 0 to 1. The average of the 9 nearest points of the depth
// map makes the border of the shadow smooth.
float GetShadow(float4 positionNDC)
{
	// NDC:   +---------+        UV: +----------->
	//       /   1     /|            |(0, 0)    |
	//      +----|----+ |            |          |
	//      |    |    | |            |          |
	//   -1 -----+----- 1            |          |
	//      |    |    |/             |----------+
	//      +----|----+              V        (1, 1)
	//          -1
	float actualDepth = 1.0f - positionNDC.z / positionNDC.w;
	float2 shadowUV = positionNDC.xy / positionNDC.w;
	shadowUV = (shadowUV + 1.0f) * 0.5f;
	shadowUV.y = 1.0f - shadowUV.y;
	// The depth map knows nothing about what is outside of it or too far from the light
	if (saturate(shadowUV.x) != shadowUV.x || saturate(shadowUV.y) != shadowUV.y || actualDepth < 0.0f)
		return 0.0f;

	// Load does not need a sampler, because not every GPU can filter a texture of 32 bits
	uint width, height;
	depthMap.GetDimensions(width, height);
	int2 lastPixel = int2(width, height) - 1;
	int2 center = int2(shadowUV * float2(width, height));
	float shadow = 0.0f;
	for (int y = -1; y <= 1; ++y)
	{
		for (int x = -1; x <= 1; ++x)
		{
			float savedDepth = depthMap.Load(int3(clamp(center + int2(x, y), int2(0, 0), lastPixel), 0)).r;
			shadow += savedDepth > actualDepth + depthBias ? 1.0f : 0.0f;
		}
	}
	return shadow / 9.0f;
}

// How much of a point or spot light something blocks, from 0 to 1. The offset goes from the light to this point, and the
// half width is the one of the map at one unit from the light. The first map is 1, and zero means no shadows.
// The math is the same as in LocalShadowCamera.
float GetLocalShadow(uint map, float3 offset, float3 look, float halfWidth, float range, float3 worldNormal)
{
	if (map == 0)
		return 0.0f;

	uint width, height;
	localDepthMaps.GetDimensions(width, height);
	int mapSize = int(width / SHADOW_ATLAS_SIDE);
	halfWidth *= mapSize / (mapSize - 8.0f); // the border has 4 pixels in each side

	// Moving the point away from its own surface works for every angle, unlike adding to the depth
	float pixelSize = 2.0f * halfWidth * dot(offset, look) / mapSize;
	offset += worldNormal * (pixelSize * localShadowBias);

	float3 right = normalize(cross(abs(look.y) < 0.99f ? float3(0.0f, 1.0f, 0.0f) : float3(0.0f, 0.0f, 1.0f), look));
	float3 up = cross(look, right);
	float depth = max(dot(offset, look), 0.0001f);
	float2 shadowUV = float2(dot(offset, right), -dot(offset, up)) / (depth * halfWidth) * 0.5f + 0.5f;
	float actualDepth = 1.0f - depth / range;

	int2 corner = int2((map - 1) % SHADOW_ATLAS_SIDE, (map - 1) / SHADOW_ATLAS_SIDE) * mapSize;
	int2 center = int2(floor(shadowUV * mapSize));
	float shadow = 0.0f;
	for (int y = -1; y <= 1; ++y)
	{
		for (int x = -1; x <= 1; ++x)
		{
			int2 pixel = clamp(center + int2(x, y), int2(0, 0), int2(mapSize - 1, mapSize - 1));
			shadow += localDepthMaps.Load(int3(corner + pixel, 0)).r > actualDepth ? 1.0f : 0.0f;
		}
	}
	return shadow / 9.0f;
}

// Which face of the cube around a point light has this point, in the order of LocalShadowCamera
uint GetCubeFace(float3 offset, out float3 look)
{
	float3 size = abs(offset);
	uint axis = size.x >= size.y && size.x >= size.z ? 0 : (size.y >= size.z ? 1 : 2);
	bool negative = offset[axis] < 0.0f;
	look = float3(axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f) * (negative ? -1.0f : 1.0f);
	return axis * 2 + (negative ? 1 : 0);
}

// Adds what a light at some position gives to this point. The strength is less than one outside of the full light.
// The last four parameters are for GetLocalShadow.
void AddLocalLight(float3 toLight, float range, float strength, float3 lightDiffuse, float3 lightSpecular,
	float3 normal, float3 dirToView, inout float3 diffuse, inout float3 specular,
	uint shadowMap, float3 shadowLook, float shadowHalfWidth, float3 worldNormal)
{
	float distanceToLight = length(toLight);
	if (distanceToLight >= range || strength <= 0.0f)
		return;

	float3 dirToLight = toLight / max(distanceToLight, 0.0001f);
	float diffuseIntensity = saturate(dot(dirToLight, normal));
	if (diffuseIntensity <= 0.0f)
		return;

	strength *= 1.0f - GetLocalShadow(shadowMap, -toLight, shadowLook, shadowHalfWidth, range, worldNormal);

	// Smooth, and exactly zero at the range
	float distanceRatio = distanceToLight / range;
	float attenuation = 1.0f - distanceRatio * distanceRatio;
	attenuation *= attenuation * strength;

	float3 halfAngle = normalize(dirToLight + dirToView);
	float specularIntensity = pow(saturate(dot(halfAngle, normal)), MaterialPower);
	diffuse += attenuation * diffuseIntensity * lightDiffuse;
	specular += attenuation * specularIntensity * lightSpecular;
}

float4 PS(VS_OUTPUT input) : SV_Target
{
	// Renormalize normals from vertex shader
	float3 worldNormal = normalize(input.worldNormal);
	float3 worldTangent = normalize(input.worldTangent);
	float3 worldBinormal = normalize(cross(worldNormal, worldTangent));
	float3 dirToLight = normalize(input.dirToLight);
	float3 dirToView = normalize(input.dirToView);

	float3 normal = worldNormal;
	if (normalMapWeight != 0.0f)
	{
		float3x3 TBNW = { worldTangent, worldBinormal, worldNormal };
		float4 normalColor = normalMap.Sample(textureSampler, input.texCoord);
		float3 normalSampled = (normalColor.xyz * 2.0f) - 1.0f;
		normal = mul(normalSampled, TBNW);
	}

	float4 ambient = LightAmbient * MaterialAmbient;
	if (aoMapWeight != 0.0f)
		ambient += aoMap.Sample(textureSampler, input.texCoord);

	float diffuseIntensity = saturate(dot(dirToLight, normal));
	float4 diffuse = diffuseIntensity * LightDiffuse * MaterialDiffuse;

	float3 halfAngle = normalize(dirToLight + dirToView);
	float specularBase = saturate(dot(halfAngle, normal));
	float specularIntensity = pow(specularBase, MaterialPower);
	float4 specular = specularIntensity * LightSpecular * MaterialSpecular;

	float4 textureColor = diffuseMap.Sample(textureSampler, input.texCoord);
	float specularFactor = 1.0f;
	if (specularMapWeight > 0.0f)
		specularFactor = specularMap.Sample(textureSampler, input.texCoord).r;

	float4 color = (ambient + diffuse) * textureColor * brightness + specular * specularFactor;

	if (useShadow)
		color = lerp(color, ambient * textureColor, GetShadow(input.positionNDC));

	// After the shadow, which is only of the directional light
	float3 localDiffuse = 0.0f;
	float3 localSpecular = 0.0f;
	for (int i = 0; i < min(PointLightCount, MAX_LOCAL_LIGHTS); ++i)
	{
		PointLight light = PointLights[i];
		float3 toLight = light.position - input.worldPosition;
		float3 look;
		uint face = GetCubeFace(-toLight, look);
		uint map = (light.shadowMaps >> (face * SHADOW_MAP_BITS)) & ((1u << SHADOW_MAP_BITS) - 1u);
		AddLocalLight(toLight, light.range, 1.0f, light.diffuse.rgb, light.specular.rgb,
			normal, dirToView, localDiffuse, localSpecular, map, look, 1.0f, worldNormal);
	}
	for (int j = 0; j < min(SpotLightCount, MAX_LOCAL_LIGHTS); ++j)
	{
		SpotLight light = SpotLights[j];
		float3 toLight = light.position - input.worldPosition;
		float3 look = light.direction / max(length(light.direction), 0.0001f);
		float cosAngle = dot(-toLight, look) / max(length(toLight), 0.0001f);
		float cosOuter = cos(light.outerAngle);
		float cone = saturate((cosAngle - cosOuter) / max(cos(light.innerAngle) - cosOuter, 0.0001f));
		AddLocalLight(toLight, light.range, cone, light.diffuse.rgb, light.specular.rgb,
			normal, dirToView, localDiffuse, localSpecular, light.shadowMap, look, tan(light.outerAngle), worldNormal);
	}
	color.rgb += localDiffuse * MaterialDiffuse.rgb * textureColor.rgb * brightness
		+ localSpecular * MaterialSpecular.rgb * specularFactor;

	return color;
}