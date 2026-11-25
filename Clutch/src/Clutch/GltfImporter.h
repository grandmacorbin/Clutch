#pragma once
#include "Clutch/Core.h"
#include <string>

namespace Clutch {

	class Scene;
	class Camera;

	// Loads glTF 2.0 scenes (.glb or .gltf), the format Blender exports with File > Export > glTF 2.0.
	// Brings in meshes with their full transforms, Principled BSDF materials (base color + texture,
	// metallic, roughness, transmission, IOR, emission), point/sun lights and the scene camera.
	namespace GltfImporter {

		struct ImportOptions
		{
			// Blender's light units (watts / sun strength) don't match Clutch's, so lights are
			// normalized: the brightest point light comes in at this brightness and the others keep
			// their ratio to it. Same idea for sun lights.
			float pointLightBrightness = 1.5f;
			float sunBrightness = 1.0f;

			bool importLights = true;
			// Move the Clutch camera to the file's first camera
			bool importCamera = true;
		};

		struct ImportResult
		{
			bool success = false;
			int objects = 0;
			int lights = 0;
			int textures = 0;
			bool camera = false;
		};

		// Adds everything in the file to `scene`. `camera` may be nullptr to skip the camera.
		CLUTCH_API ImportResult Import(Scene* scene, Camera* camera, const std::string& filePath, const ImportOptions& options = ImportOptions());

	}

}
