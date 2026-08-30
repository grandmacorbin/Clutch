
struct VSInput {
	float3 inPosition;
	float3 inNormal;
	float3 inColor;
	float2 inUV;
};

struct UniformBuffer {
	float4x4 lightSpaceMatrix;
};
ConstantBuffer<UniformBuffer> ubo;

struct PushConstants{
	float4x4 model;
};
[[vk::push_constant]]
ConstantBuffer<PushConstants> pushConstants;

struct VSOutput {
	float4 pos : SV_Position;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
	VSOutput output;
	output.pos = mul(ubo.lightSpaceMatrix, mul(pushConstants.model, float4(input.inPosition, 1.0)));
	return output;
}

[shader("fragment")]
void fragMain(VSOutput vertIn)
{
}