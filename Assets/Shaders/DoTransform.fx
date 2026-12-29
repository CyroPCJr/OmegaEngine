// Description: Simple Shader applies transformation.

cbuffer TransformBuffer : register(b0, UNIFORM_SPACE)
{
	matrix WVP;
}

struct VS_OUTPUT
{
	float4 position : SV_Position;
	float4 color : COLOR;
};

// Vertex shaders
// SDL only accepts TEXCOORD in the vertex input, numbered in the order of the attributes
VS_OUTPUT VS(float3 position : TEXCOORD0, float4 color : TEXCOORD1)
{
	VS_OUTPUT output;
	output.position = mul(float4(position, 1.0f), WVP);
	output.color = color;
	return output;
}

//	|
//	V
// Rasterizer
//	|
//	V

// Pixels shaders
float4 PS(VS_OUTPUT input) : SV_Target
{
	return input.color; // Yellow
}