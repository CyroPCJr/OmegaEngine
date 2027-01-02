// Description: Shader for generating a depth map.

cbuffer ConstantBuffer : register(b0)
{
	matrix wvp;
}

// The same as in Standard.fx
StructuredBuffer<matrix> boneTransforms : register(t21);

struct VS_INPUT
{
	float3 position : POSITION;
	float3 normal : NORMAL;
	float3 tangent : TANGENT;
	float2 texCoord	: TEXCOORD;
};

struct VS_SKINNED_INPUT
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
	float4 position : SV_POSITION;
	float4 positionNDC : TEXCOORD0;
};

VS_OUTPUT VS(VS_INPUT input)
{
	VS_OUTPUT output = (VS_OUTPUT)0;
	output.position = mul(float4(input.position, 1.0f), wvp);
	output.positionNDC = output.position;
	return output;
}

// For a BoneVertex, which the bones of a model can move
VS_OUTPUT VSSkinned(VS_SKINNED_INPUT input)
{
	float4 position = float4(input.position, 1.0f);
	if (length(input.blendWeights) > 0.0f)
	{
		float4 localPosition = position;
		position = mul(localPosition, boneTransforms[input.blendIndices[0]]) * input.blendWeights[0];
		position += mul(localPosition, boneTransforms[input.blendIndices[1]]) * input.blendWeights[1];
		position += mul(localPosition, boneTransforms[input.blendIndices[2]]) * input.blendWeights[2];
		position += mul(localPosition, boneTransforms[input.blendIndices[3]]) * input.blendWeights[3];
	}

	VS_OUTPUT output;
	output.position = mul(position, wvp);
	output.positionNDC = output.position;
	return output;
}

// For the matrix of a LocalShadowCamera, where w is the distance from the light in parts of its range
float4 PSLocal(VS_OUTPUT input) : SV_Target
{
	return float4(1.0f - input.positionNDC.w, 1.0f, 1.0f, 1.0f);
}

float4 PS(VS_OUTPUT input) : SV_Target
{
	float depth = 1.0f - input.positionNDC.z / input.positionNDC.w;
	return float4(depth, 1.0f, 1.0f, 1.0f);
}
