#define MAX_LIGHTS 4

struct VSInput {
	float3 inPosition;
	float3 inNormal;
	float3 inColor;
	float2 inUV;
};

struct UniformBuffer {
	float4x4 view;
	float4x4 proj;
	float4 viewPos;
	float4 lightPosOrDir[MAX_LIGHTS];
	float4 lightColor[MAX_LIGHTS];
	float4x4 lightSpaceMatrix;
	int lightCount;
};
ConstantBuffer<UniformBuffer> ubo;

[[vk::binding(1, 0)]]
Sampler2D shadowMap;

[[vk::binding(0, 1)]]
Sampler2D diffuseTexture;

struct PushConstants {
	float4x4 model;
	float isEmissive;
};
[[vk::push_constant]]
ConstantBuffer<PushConstants> pushConstants;

struct VSOutput {
	float4 pos : SV_Position;
	float3 worldPos;
	float3 worldNormal;
	float3 color;
	float2 uv;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
	VSOutput output;
	float4 worldPosition = mul(pushConstants.model, float4(input.inPosition, 1.0));
	output.worldPos = worldPosition.xyz;
	output.worldNormal = mul((float3x3)pushConstants.model, input.inNormal);
	output.pos = mul(ubo.proj, mul(ubo.view, worldPosition));
	output.color = input.inColor;
	output.uv = input.inUV;
	return output;
}


float ShadowFactor(float4 lightSpacePos, float3 normal, float3 lightDir)
{
	float3 projCoords = lightSpacePos.xyz / lightSpacePos.w;
	float2 shadowUV = projCoords.xy * 0.5 + 0.5;
	float currentDepth = projCoords.z;

	if(shadowUV.x < 0.0 || shadowUV.x > 1.0 || shadowUV.y < 0.0 || shadowUV.y > 1.0)
	{
		return 1.0;
	}

	float bias = max(0.005 * (1.0 - dot(normal, lightDir)), 0.0005);
	float2 texelSize = float2(1.0 / 2048.0, 1.0 / 2048.0) * 3.0;

	float shadow = 0.0;
	for (int x = -2; x <= 2; x++)
	{
		for (int y = -2; y <= 2; y++)
		{
			float2 offset = float2(x, y) * texelSize;
			float closestDepth = shadowMap.SampleLevel(shadowUV + offset, 0).r;
			shadow += (currentDepth - bias > closestDepth) ? 0.0 : 1.0;
		}
	}

	return shadow / 25.0;
}


[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_Target
{
	float3 texColor = diffuseTexture.Sample(vertIn.uv).rgb;

	if (pushConstants.isEmissive > 0.5)
	{
		float3 emissiveColor = vertIn.color * texColor * 2.0;
		return float4(emissiveColor, 1.0);
	}

	float3 normal = normalize(vertIn.worldNormal);
	float3 viewDir = normalize(ubo.viewPos.xyz - vertIn.worldPos);

	float4 lightSpacePos = mul(ubo.lightSpaceMatrix, float4(vertIn.worldPos, 1.0));
	float3 result = float3(0.0, 0.0, 0.0);

	for(int i = 0; i < ubo.lightCount; i++)
	{
		float3 lightDir;
		float attenuation = 1.0;
		if(ubo.lightPosOrDir[i].w > 0.0)
			lightDir = normalize(-ubo.lightPosOrDir[i].xyz);

		else
		{
			float3 toLight = ubo.lightPosOrDir[i].xyz - vertIn.worldPos;
			float distance = length(toLight);
			lightDir = normalize(toLight);
			attenuation = 1.0 / (1.0 + 0.09 * distance + 0.032 * distance * distance);
		}
			


		float3 halfDir = normalize(lightDir + viewDir);

		float3 ambient = 0.1 * ubo.lightColor[i].rgb * attenuation;

		float diff = max(dot(normal, lightDir), 0.0);
		float3 diffuse = diff * ubo.lightColor[i].rgb * attenuation;

		float spec = pow(max(dot(normal, halfDir), 0.0), 32);
		float3 specular = 0.5 * spec * ubo.lightColor[i].rgb * attenuation;

		float shadow = (ubo.lightPosOrDir[i].w > 0.0) ? ShadowFactor(lightSpacePos, normal, lightDir) : 1.0;
		result += ambient + shadow * (diffuse + specular);
	}

	result *= texColor;
	return float4(result, 1.0);
}