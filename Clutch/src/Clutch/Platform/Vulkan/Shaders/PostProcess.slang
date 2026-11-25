// Final full-screen pass: takes the offscreen scene image and writes it to the swapchain,
// applying the selected anti-aliasing on the way.

// Must match Clutch::AntiAliasing
#define AA_OFF  0
#define AA_FXAA 1
#define AA_SSAA 2

[[vk::binding(0, 0)]]
Sampler2D sceneColor; // linear filtering, clamp to edge

struct PushConstants {
	int mode;
	int scale;           // SSAA: source pixels per output pixel along each axis (2 or 3). 1 otherwise.
	float2 texelSize;    // 1 / source image size
};
[[vk::push_constant]]
ConstantBuffer<PushConstants> pushConstants;

struct VSOutput {
	float4 pos : SV_Position;
	float2 uv;
};

// One triangle that covers the whole screen (cheaper than a quad, no vertex buffer needed)
[shader("vertex")]
VSOutput vertMain(uint vertexID : SV_VertexID)
{
	VSOutput output;
	output.uv = float2((vertexID << 1) & 2, vertexID & 2);
	output.pos = float4(output.uv * 2.0 - 1.0, 0.0, 1.0);
	return output;
}


// Perceived brightness. The image is sampled as linear color, sqrt brings it close to how bright it looks,
// which is what edge detection should compare.
float Luma(float3 color)
{
	return sqrt(dot(color, float3(0.299, 0.587, 0.114)));
}


// FXAA (based on Timothy Lottes' FXAA 3.11 "PC quality lite" variant).
// Looks at the brightness of the 4 diagonal neighbours to find the direction of an edge,
// then blurs only along that edge, so detail across the edge stays sharp.
#define FXAA_SPAN_MAX   8.0          // longest blur, in pixels
#define FXAA_REDUCE_MUL (1.0 / 8.0)  // how much dark areas reduce the blur
#define FXAA_REDUCE_MIN (1.0 / 128.0)

float3 Fxaa(float2 uv, float2 texel)
{
	float3 rgbNW = sceneColor.SampleLevel(uv + float2(-1.0, -1.0) * texel, 0).rgb;
	float3 rgbNE = sceneColor.SampleLevel(uv + float2( 1.0, -1.0) * texel, 0).rgb;
	float3 rgbSW = sceneColor.SampleLevel(uv + float2(-1.0,  1.0) * texel, 0).rgb;
	float3 rgbSE = sceneColor.SampleLevel(uv + float2( 1.0,  1.0) * texel, 0).rgb;
	float3 rgbM  = sceneColor.SampleLevel(uv, 0).rgb;

	float lumaNW = Luma(rgbNW);
	float lumaNE = Luma(rgbNE);
	float lumaSW = Luma(rgbSW);
	float lumaSE = Luma(rgbSE);
	float lumaM  = Luma(rgbM);

	float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
	float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));

	// Edge direction: perpendicular to the brightness gradient
	float2 dir;
	dir.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE));
	dir.y =  ((lumaNW + lumaSW) - (lumaNE + lumaSE));

	float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * (0.25 * FXAA_REDUCE_MUL), FXAA_REDUCE_MIN);
	float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
	dir = clamp(dir * rcpDirMin, -FXAA_SPAN_MAX, FXAA_SPAN_MAX) * texel;

	// Two candidate blurs along the edge: a short one and a longer one
	float3 rgbA = 0.5 * (
		sceneColor.SampleLevel(uv + dir * (1.0 / 3.0 - 0.5), 0).rgb +
		sceneColor.SampleLevel(uv + dir * (2.0 / 3.0 - 0.5), 0).rgb);
	float3 rgbB = rgbA * 0.5 + 0.25 * (
		sceneColor.SampleLevel(uv + dir * -0.5, 0).rgb +
		sceneColor.SampleLevel(uv + dir * 0.5, 0).rgb);

	// If the longer blur picked up colors from outside the local range it crossed into other detail,
	// so fall back to the short one
	float lumaB = Luma(rgbB);
	if (lumaB < lumaMin || lumaB > lumaMax)
		return rgbA;
	return rgbB;
}


// Supersampling resolve: the scene was rendered `scale` times larger in each direction,
// so each output pixel averages its scale x scale block of source pixels.
float3 SsaaResolve(int2 outputPixel, int scale)
{
	int2 base = outputPixel * scale;
	float3 sum = float3(0.0);
	for (int y = 0; y < scale; y++)
		for (int x = 0; x < scale; x++)
			sum += sceneColor.Load(int3(base + int2(x, y), 0)).rgb;
	return sum / float(scale * scale);
}


[shader("fragment")]
float4 fragMain(VSOutput input) : SV_Target
{
	int2 outputPixel = int2(input.pos.xy);

	float3 color;
	if (pushConstants.mode == AA_SSAA)
		color = SsaaResolve(outputPixel, pushConstants.scale);
	else if (pushConstants.mode == AA_FXAA)
		color = Fxaa(input.uv, pushConstants.texelSize);
	else
		color = sceneColor.Load(int3(outputPixel, 0)).rgb;

	return float4(color, 1.0);
}
