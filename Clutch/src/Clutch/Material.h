#pragma once
#include "glm/glm.hpp"

namespace Clutch {

	// Surface properties for a SceneObject. These go to the GPU every frame through the
	// object data buffer, so editing them at runtime takes effect immediately.
	struct Material
	{
		glm::vec3 baseColor = glm::vec3(1.0f); // multiplied with the object's texture
		float metallic = 0.0f;                 // 0 = plastic/stone, 1 = metal (reflection tinted by baseColor)
		float roughness = 0.5f;                // 0 = mirror, 1 = no reflection
		float transmission = 0.0f;             // 1 = glass: light passes through and refracts
		float ior = 1.5f;                      // index of refraction for transmissive objects (glass ~1.5, water ~1.33)
	};

}
