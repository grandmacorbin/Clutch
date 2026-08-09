
struct GridUniformBuffer {
	float4x4 invViewProj;
	float4x4 viewProj;
	float4 cameraPos;
};
ConstantBuffer<GridUniformBuffer> ubo;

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

struct FSOutput {
    float4 color : SV_Target;
    float depth : SV_Depth;
};

[shader("fragment")]
FSOutput fragMain(VSOutput input)
{
    FSOutput output;

    float4 farPoint = mul(ubo.invViewProj, float4(input.ndc, 1.0, 1.0));
    farPoint /= farPoint.w;

    float3 rayOrigin = ubo.cameraPos.xyz;
    float3 rayDir = normalize(farPoint.xyz - rayOrigin);

    if (abs(rayDir.y) < 0.0001)
        discard;

    float t = -rayOrigin.y / rayDir.y;
    if (t < 0.0)
        discard;

    float3 worldPos = rayOrigin + rayDir * t;

    float4 clipPos = mul(ubo.viewProj, float4(worldPos, 1.0));
    output.depth = clipPos.z / clipPos.w;

    float dist = length(worldPos - rayOrigin);

    float gridSize = 1.0;
    float2 coord = worldPos.xz / gridSize;
    float2 deriv = fwidth(coord);
    float2 gridAA = abs(frac(coord - 0.5) - 0.5) / deriv;
    float lineIntensity = 1.0 - saturate(min(gridAA.x, gridAA.y));

    float maxDistance = 100.0;
    float fade = 1.0 - saturate(dist / maxDistance);

    float alpha = lineIntensity * fade;
    if (alpha <= 0.001)
        discard;

    float3 lineColor = float3(0.5, 0.5, 0.5);
    output.color = float4(lineColor, alpha);
    return output;
}