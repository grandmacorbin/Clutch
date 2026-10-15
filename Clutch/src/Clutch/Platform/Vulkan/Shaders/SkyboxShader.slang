struct SkyboxUniformBuffer {
	float4x4 invViewProj;
	float4 cameraPos;
	float4 horizonColor;
	float4 zenithColor;
	float4 starParams;
};
ConstantBuffer<SkyboxUniformBuffer> ubo;

struct VSOutput {
	float4 pos : SV_Position;
	float2 ndc;
};

[shader("vertex")]
VSOutput vertMain(uint vertexID : SV_VertexID) {
	VSOutput output;

	float2 positions[3] = {
		float2(-1.0, -1.0),
		float2(3.0, -1.0),
		float2(-1.0, 3.0)
	};

	float2 pos = positions[vertexID];
	output.pos = float4(pos, 0.0, 1.0);
	output.ndc = pos;
	return output;
}

float3 hash33(float3 p)
{
	p = float3(dot(p, float3(127.1, 311.7, 74.7)),
	           dot(p, float3(269.5, 183.3, 246.1)),
	           dot(p, float3(113.5, 271.9, 124.6)));
	return frac(sin(p) * 43758.5453123);
}

float3 Stars(float3 dir, float intensity, float density)
{
	if (intensity <= 0.0)
		return float3(0.0);

	float3 cellPos = dir * density;
	float3 cell = floor(cellPos);
	float3 local = frac(cellPos) - 0.5;

	float3 rnd = hash33(cell);
	if (rnd.z > 0.15)
		return float3(0.0);

	float3 offset = (hash33(cell + 17.13) - 0.5) * 0.5;
	float d = length(local - offset);

	float core = smoothstep(0.055, 0.0, d);
	float halo = smoothstep(0.16, 0.0, d) * 0.25;

	float brightness = 0.35 + rnd.x * 0.65;
	float3 tint = lerp(float3(0.75, 0.85, 1.0), float3(1.0, 0.9, 0.75), rnd.y);

	return tint * (core + halo) * brightness * intensity;
}

[shader("fragment")]
float4 fragMain(VSOutput input) : SV_Target
{
	float4 farPoint = mul(ubo.invViewProj, float4(input.ndc, 1.0, 1.0));
	farPoint /= farPoint.w;

	float3 rayOrigin = ubo.cameraPos.xyz;
	float3 rayDir = normalize(farPoint.xyz - rayOrigin);

	float t = saturate(rayDir.y * 0.5 + 0.5);
	float3 skyColor = lerp(ubo.horizonColor.rgb, ubo.zenithColor.rgb, t);
	skyColor += Stars(rayDir, ubo.starParams.x, ubo.starParams.y);

	return float4(skyColor, 1.0);
}
