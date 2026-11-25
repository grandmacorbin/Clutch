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
	float4 skyHorizon;
	float4 skyZenith;
	int lightCount;
	int useRayTracedShadows;
	int useRayTracedReflections;
};
ConstantBuffer<UniformBuffer> ubo;

[[vk::binding(1, 0)]]
Sampler2D shadowMap;

[[vk::binding(2, 0)]]
RaytracingAccelerationStructure sceneTLAS;

// Must match VulkanTLAS::GPUObjectData. Indexed by object index / instanceCustomIndex.
struct ObjectData {
	uint64_t vertexAddress;
	uint64_t indexAddress;
	float4 baseColor;
	float metallic;
	float roughness;
	float emissive;
	uint textureIndex;
	float transmission;
	float ior;
	float pad0;
	float pad1;
};
[[vk::binding(3, 0)]]
StructuredBuffer<ObjectData> objectData;

// Every scene texture, indexed by ObjectData.textureIndex. Must match MAX_TEXTURES in VulkanUniformBuffer.h
#define MAX_TEXTURES 64
[[vk::binding(4, 0)]]
Sampler2D sceneTextures[MAX_TEXTURES];

[[vk::binding(0, 1)]]
Sampler2D diffuseTexture;

// Must match VulkanTLAS::OPAQUE_MASK
#define SHADOW_CASTER_MASK 0x01
// Must match VulkanTLAS::GLASS_MASK
#define GLASS_MASK 0x04
#define ALL_MASK 0xFF
// Must match VulkanTLAS::EMISSIVE_MASK. Opaque + emissive = everything except glass.
#define NON_GLASS_MASK 0x03

// How many glass surfaces a refracted ray may pass through (a sphere is 2: in and out)
#define MAX_GLASS_BOUNCES 12
// How much light a glass object lets through to the shadow behind it
#define GLASS_SHADOW_TRANSMITTANCE 0.75

// Clutch::Vertex is position(3) normal(3) color(3) uv(2) = 11 floats, tightly packed
#define VERTEX_STRIDE_FLOATS 11
#define VERTEX_NORMAL_OFFSET 3
#define VERTEX_UV_OFFSET 9

struct PushConstants {
	float4x4 model;
	float isEmissive;
	uint objectIndex;
	float isSelected;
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


// True if anything with the given instance mask lies between the point and the light
bool ShadowRayBlocked(float3 origin, float3 lightDir, float maxDistance, uint mask)
{
	RayDesc ray;
	ray.Origin = origin;
	ray.Direction = lightDir;
	ray.TMin = 0.001;
	ray.TMax = maxDistance;

	// We only need to know if *anything* is in the way, so stop at the first hit
	RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_FORCE_OPAQUE | RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES> query;
	query.TraceRayInline(sceneTLAS, RAY_FLAG_NONE, mask, ray);
	query.Proceed();

	return query.CommittedStatus() == COMMITTED_TRIANGLE_HIT;
}


// Casts a ray from the surface toward the light. Opaque objects block it fully, glass only partly
// (real glass focuses light rather than blocking it; a lighter shadow is a cheap approximation).
float RayTracedShadow(float3 worldPos, float3 normal, float3 lightDir, float maxDistance)
{
	// Push the origin off the surface (on the side facing the light) so the ray
	// doesn't immediately hit the triangle it started on.
	float3 offsetNormal = dot(normal, lightDir) >= 0.0 ? normal : -normal;
	float3 origin = worldPos + offsetNormal * 0.01;

	if (ShadowRayBlocked(origin, lightDir, maxDistance, SHADOW_CASTER_MASK))
		return 0.0;
	if (ShadowRayBlocked(origin, lightDir, maxDistance, GLASS_MASK))
		return GLASS_SHADOW_TRANSMITTANCE;
	return 1.0;
}


// Same gradient as SkyboxShader (without stars), used when a reflection ray hits nothing
float3 SkyColor(float3 dir)
{
	float t = saturate(dir.y * 0.5 + 0.5);
	return lerp(ubo.skyHorizon.rgb, ubo.skyZenith.rgb, t);
}


// Direct lighting from every light at one surface point. Used for both the
// rasterized surface and for whatever a reflection ray hits.
float3 ShadeDirect(float3 worldPos, float3 normal, float3 viewDir, float3 albedo, float metallic, float roughness)
{
	float4 lightSpacePos = mul(ubo.lightSpaceMatrix, float4(worldPos, 1.0));

	// Rougher surfaces get a wider, dimmer highlight
	float shininess = lerp(256.0, 8.0, roughness);
	// Metals tint their highlight with their own color, non-metals keep it white
	float3 specularTint = lerp(float3(1.0), albedo, metallic);

	float3 result = float3(0.0);
	for(int i = 0; i < ubo.lightCount; i++)
	{
		float3 lightDir;
		float attenuation = 1.0;
		float lightDistance = 10000.0;
		if(ubo.lightPosOrDir[i].w > 0.0)
			lightDir = normalize(-ubo.lightPosOrDir[i].xyz);
		else
		{
			float3 toLight = ubo.lightPosOrDir[i].xyz - worldPos;
			float distance = length(toLight);
			lightDistance = distance;
			lightDir = normalize(toLight);
			attenuation = 1.0 / (1.0 + 0.09 * distance + 0.032 * distance * distance);
		}

		float3 lightColor = ubo.lightColor[i].rgb * attenuation;
		float3 halfDir = normalize(lightDir + viewDir);

		float3 ambient = 0.1 * lightColor;
		// Metals have no diffuse: all their light comes from specular + reflection
		float3 diffuse = max(dot(normal, lightDir), 0.0) * lightColor * (1.0 - metallic);
		float3 specular = 0.5 * pow(max(dot(normal, halfDir), 0.0), shininess) * lightColor * specularTint;

		float shadow = 1.0;
		if (ubo.useRayTracedShadows != 0)
			shadow = RayTracedShadow(worldPos, normal, lightDir, lightDistance);
		else if (ubo.lightPosOrDir[i].w > 0.0)
			shadow = ShadowFactor(lightSpacePos, normal, lightDir);

		result += (ambient + shadow * diffuse) * albedo + shadow * specular;
	}
	return result;
}


float3 LoadNormal(float* vertices, uint index)
{
	uint base = index * VERTEX_STRIDE_FLOATS + VERTEX_NORMAL_OFFSET;
	return float3(vertices[base], vertices[base + 1], vertices[base + 2]);
}


float2 LoadUV(float* vertices, uint index)
{
	uint base = index * VERTEX_STRIDE_FLOATS + VERTEX_UV_OFFSET;
	return float2(vertices[base], vertices[base + 1]);
}


// Everything about the closest surface a ray hit
struct SurfaceHit
{
	bool hit;
	float3 position;
	float3 normal;          // interpolated vertex normal in world space, NOT flipped (points out of a sphere)
	float3 geometricNormal; // the triangle's true face normal, on the same side as `normal`
	float3 albedo;     // texture * baseColor
	ObjectData object;
};


// Finds the closest surface along a ray and gathers its position, normal and color.
// mask picks which instances can be hit (see the *_MASK defines).
SurfaceHit TraceClosest(float3 origin, float3 direction, uint mask)
{
	SurfaceHit result;
	result.hit = false;

	RayDesc ray;
	ray.Origin = origin;
	ray.Direction = direction;
	ray.TMin = 0.001;
	ray.TMax = 1000.0;

	// Need the *closest* hit here (not just any hit), so let Proceed() run to completion
	RayQuery<RAY_FLAG_FORCE_OPAQUE | RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES> query;
	query.TraceRayInline(sceneTLAS, RAY_FLAG_NONE, mask, ray);
	while (query.Proceed()) {}

	if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
		return result;

	// instanceCustomIndex was set to the object index when the TLAS was built
	ObjectData hitObject = objectData[query.CommittedInstanceID()];

	// Fetch the hit triangle's 3 vertices straight from the object's buffers
	uint* indices = (uint*)hitObject.indexAddress;
	float* vertices = (float*)hitObject.vertexAddress;
	uint primitive = query.CommittedPrimitiveIndex();
	uint i0 = indices[primitive * 3 + 0];
	uint i1 = indices[primitive * 3 + 1];
	uint i2 = indices[primitive * 3 + 2];

	// Barycentrics give the weights of vertices 1 and 2; vertex 0 gets the rest
	float2 bary = query.CommittedTriangleBarycentrics();
	float3 weights = float3(1.0 - bary.x - bary.y, bary.x, bary.y);
	float3 objectNormal = LoadNormal(vertices, i0) * weights.x
	                    + LoadNormal(vertices, i1) * weights.y
	                    + LoadNormal(vertices, i2) * weights.z;
	float2 uv = LoadUV(vertices, i0) * weights.x
	          + LoadUV(vertices, i1) * weights.y
	          + LoadUV(vertices, i2) * weights.z;

	// NonUniformResourceIndex: neighbouring pixels can hit different objects, so the index
	// isn't the same across the whole draw. SampleLevel(.., 0) because there are no
	// screen-space derivatives for a ray hit to pick a mip with.
	float3 texColor = sceneTextures[NonUniformResourceIndex(hitObject.textureIndex)].SampleLevel(uv, 0).rgb;

	result.hit = true;
	result.position = origin + direction * query.CommittedRayT();
	// Object -> world for normals is the inverse transpose of the object's transform.
	// mul(n, worldToObject) is exactly that (row vector times the inverse).
	float3x3 worldToObject = (float3x3)query.CommittedWorldToObject3x4();
	result.normal = normalize(mul(objectNormal, worldToObject));

	// The flat face normal from the triangle's corners. Smoothed normals can tilt to the "wrong"
	// side of the real surface near edges, so anything that decides which side of the surface
	// a ray is on (entering/exiting, where to start the next ray) uses this one instead.
	float3 p0 = float3(vertices[i0 * VERTEX_STRIDE_FLOATS], vertices[i0 * VERTEX_STRIDE_FLOATS + 1], vertices[i0 * VERTEX_STRIDE_FLOATS + 2]);
	float3 p1 = float3(vertices[i1 * VERTEX_STRIDE_FLOATS], vertices[i1 * VERTEX_STRIDE_FLOATS + 1], vertices[i1 * VERTEX_STRIDE_FLOATS + 2]);
	float3 p2 = float3(vertices[i2 * VERTEX_STRIDE_FLOATS], vertices[i2 * VERTEX_STRIDE_FLOATS + 1], vertices[i2 * VERTEX_STRIDE_FLOATS + 2]);
	float3 geometric = normalize(mul(cross(p1 - p0, p2 - p0), worldToObject));
	result.geometricNormal = dot(geometric, result.normal) < 0.0 ? -geometric : geometric;
	result.albedo = texColor * hitObject.baseColor.rgb;
	result.object = hitObject;
	return result;
}


// Lights a hit surface as if it were opaque (no further reflection/refraction rays)
float3 ShadeHitOpaque(SurfaceHit hit, float3 rayDirection)
{
	if (hit.object.emissive > 0.5)
		return hit.albedo * 2.0;

	// Double-sided: make the normal face back toward where the ray came from
	float3 normal = dot(hit.normal, rayDirection) > 0.0 ? -hit.normal : hit.normal;
	return ShadeDirect(hit.position, normal, -rayDirection, hit.albedo, hit.object.metallic, hit.object.roughness);
}


// Follows a ray through glass. `hit` is the first surface the ray reached travelling along `direction`.
// Each glass surface bends the ray (Snell's law); the first non-glass surface or the sky ends the path.
// Written as a loop because shaders can't recurse.
float3 TraceThroughGlass(SurfaceHit hit, float3 direction)
{
	float3 throughput = float3(1.0);

	for (int bounce = 0; bounce < MAX_GLASS_BOUNCES; bounce++)
	{
		if (!hit.hit)
			return throughput * SkyColor(direction);
		if (hit.object.transmission < 0.5)
			return throughput * ShadeHitOpaque(hit, direction);

		// Entering if the ray goes against the outward face, exiting if it goes with it
		bool entering = dot(hit.geometricNormal, direction) < 0.0;
		float3 facingNormal = entering ? hit.normal : -hit.normal;
		float3 facingGeometric = entering ? hit.geometricNormal : -hit.geometricNormal;
		// eta = n_from / n_to: air -> glass is 1/ior, glass -> air is ior
		float eta = entering ? 1.0 / hit.object.ior : hit.object.ior;

		float3 newDirection = refract(direction, facingNormal, eta);
		// refract() returns zero when the angle is too steep to leave the glass:
		// total internal reflection, so the ray bounces back inside instead
		if (dot(newDirection, newDirection) == 0.0)
			newDirection = reflect(direction, facingNormal);

		// Tinted glass colors the light each time it enters
		if (entering)
			throughput *= hit.albedo;

		// Start the next ray just past the surface, on the side it's heading to
		float3 side = dot(newDirection, facingGeometric) < 0.0 ? -facingGeometric : facingGeometric;
		float3 origin = hit.position + side * 0.002;

		direction = newDirection;
		hit = TraceClosest(origin, direction, ALL_MASK);

		// Out of bounces (looking through many pieces, or stuck bouncing inside one):
		// look straight through any remaining glass to the first solid surface
		if (bounce == MAX_GLASS_BOUNCES - 1 && hit.hit && hit.object.transmission > 0.5)
			hit = TraceClosest(origin, direction, NON_GLASS_MASK);
	}

	if (!hit.hit)
		return throughput * SkyColor(direction);
	return throughput * ShadeHitOpaque(hit, direction);
}


// Traces one reflection ray and returns the color it sees.
// offsetNormal: which side of the surface to start on (the face normal pointing toward the viewer)
float3 TraceReflection(float3 worldPos, float3 offsetNormal, float3 direction)
{
	SurfaceHit hit = TraceClosest(worldPos + offsetNormal * 0.01, direction, ALL_MASK);
	if (!hit.hit)
		return SkyColor(direction);

	// Reflection of a glass object: look through it
	if (hit.object.transmission > 0.5)
		return TraceThroughGlass(hit, direction);

	return ShadeHitOpaque(hit, direction);
}


// What a glass surface looks like from the camera: a Fresnel mix of the refracted view through it
// and the reflection off it, plus the lights' highlights.
float3 ShadeGlass(float3 worldPos, float3 normal, float3 geometricNormal, float3 viewDir, float3 albedo, ObjectData self)
{
	float3 incoming = -viewDir;

	// Schlick Fresnel with F0 from the IOR: ((1 - n) / (1 + n))^2, 0.04 for ior 1.5
	float r0 = (1.0 - self.ior) / (1.0 + self.ior);
	r0 = r0 * r0;
	float cosTheta = saturate(dot(normal, viewDir));
	float fresnel = r0 + (1.0 - r0) * pow(1.0 - cosTheta, 5.0);

	// Bend into the glass and follow the ray out the other side
	float3 refractDir = refract(incoming, normal, 1.0 / self.ior);
	// geometricNormal faces the camera, so the inside of the glass is behind it
	float3 side = dot(refractDir, geometricNormal) < 0.0 ? -geometricNormal : geometricNormal;
	SurfaceHit inside = TraceClosest(worldPos + side * 0.002, refractDir, ALL_MASK);
	float3 refracted = TraceThroughGlass(inside, refractDir) * albedo;

	float3 reflected = TraceReflection(worldPos, geometricNormal, reflect(incoming, normal));

	// albedo 0 makes ShadeDirect return only the specular highlights
	float3 highlights = ShadeDirect(worldPos, normal, viewDir, float3(0.0), 0.0, self.roughness);

	return lerp(refracted, reflected, fresnel) + highlights;
}


// Editor selection highlight: a light orange tint plus a bright rim around the silhouette
#define SELECTION_COLOR float3(1.0, 0.55, 0.1)

float3 ApplySelectionHighlight(float3 color, float3 normal, float3 viewDir)
{
	float rim = pow(1.0 - saturate(dot(normal, viewDir)), 2.0);
	return lerp(color, SELECTION_COLOR, 0.15) + SELECTION_COLOR * rim * 0.8;
}


[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_Target
{
	ObjectData self = objectData[pushConstants.objectIndex];
	float3 albedo = diffuseTexture.Sample(vertIn.uv).rgb * self.baseColor.rgb;

	float3 normal = normalize(vertIn.worldNormal);
	float3 viewDir = normalize(ubo.viewPos.xyz - vertIn.worldPos);
	// Culling is off, so we may be looking at the back of a triangle
	if (dot(normal, viewDir) < 0.0)
		normal = -normal;

	// This triangle's flat face normal (from screen-space derivatives of the position), facing the camera.
	// Used to start secondary rays on the correct side of the surface.
	float3 geometricNormal = normalize(cross(ddx(vertIn.worldPos), ddy(vertIn.worldPos)));
	if (dot(geometricNormal, viewDir) < 0.0)
		geometricNormal = -geometricNormal;

	if (pushConstants.isEmissive > 0.5)
	{
		float3 emissiveColor = vertIn.color * albedo * 2.0;
		if (pushConstants.isSelected > 0.5)
			emissiveColor = ApplySelectionHighlight(emissiveColor, normal, viewDir);
		return float4(emissiveColor, 1.0);
	}

	float3 color = ShadeDirect(vertIn.worldPos, normal, viewDir, albedo, self.metallic, self.roughness);

	// The reflections toggle also covers refraction: both need the TLAS lookups
	if (ubo.useRayTracedReflections != 0)
	{
		// Fresnel (Schlick): non-metals reflect ~4% head-on and much more at grazing angles,
		// metals reflect their own color at every angle.
		float3 F0 = lerp(float3(0.04), albedo, self.metallic);
		float NdotV = saturate(dot(normal, viewDir));
		float3 fresnel = F0 + (1.0 - F0) * pow(1.0 - NdotV, 5.0);

		// No blurry reflections yet, so roughness just fades the reflection out
		float smoothness = 1.0 - self.roughness;
		float3 reflectionWeight = fresnel * smoothness * smoothness;

		// Skip the ray entirely where it would barely contribute
		if (self.transmission < 1.0 && max(reflectionWeight.r, max(reflectionWeight.g, reflectionWeight.b)) > 0.01)
		{
			float3 reflectDir = reflect(-viewDir, normal);
			float3 reflection = TraceReflection(vertIn.worldPos, geometricNormal, reflectDir);
			color = lerp(color, reflection, reflectionWeight);
		}

		// Glass: blend toward the see-through look by the transmission slider
		if (self.transmission > 0.0)
		{
			float3 glass = ShadeGlass(vertIn.worldPos, normal, geometricNormal, viewDir, albedo, self);
			color = lerp(color, glass, self.transmission);
		}
	}

	if (pushConstants.isSelected > 0.5)
		color = ApplySelectionHighlight(color, normal, viewDir);

	return float4(color, 1.0);
}
