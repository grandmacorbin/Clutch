struct VSInput {
	float3 inPosition;
	float3 inColor;
};

struct UniformBuffer {
	float4x4 view;
	float4x4 proj;
};
ConstantBuffer<UniformBuffer> ubo;

struct PushConstants {
	float4x4 model;
};
[[vk::push_constant]]
ConstantBuffer<PushConstants> pushConstants;

struct VSOutput {
	float4 pos : SV_Position;
	float3 color;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
	VSOutput output;
	output.pos = mul(ubo.proj, mul(ubo.view, mul(pushConstants.model, float4(input.inPosition, 1.0))));
	output.color = input.inColor;
	return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_Target
{
	return float4(vertIn.color, 1.0);
}