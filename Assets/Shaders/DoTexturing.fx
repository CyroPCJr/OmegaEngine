// Description: Simple shader that applies transformation and texturing.

cbuffer TransformBuffer : register(b0, UNIFORM_SPACE)
{
	matrix WVP;
}

Texture2D textureMap : register(t0, TEXTURE_SPACE);
SamplerState textureSampler : register(s0, TEXTURE_SPACE);

// SDL only accepts TEXCOORD in the vertex input, numbered in the order of the attributes
struct VS_INPUT
{
	float3 position	: TEXCOORD0;
	float2 texCoord	: TEXCOORD1;
};

struct VS_OUTPUT
{
	float4 position : SV_Position;
	float2 texCoord	: TEXCOORD;
};

VS_OUTPUT VS(VS_INPUT input)
{
	VS_OUTPUT output;
	output.position = mul(float4(input.position, 1.0f), WVP);
	output.texCoord = input.texCoord;
	return output;
}

float4 PS(VS_OUTPUT input) : SV_Target
{
	return textureMap.Sample(textureSampler, input.texCoord);
}