#include "ctpch.h"
#include "Clutch/GltfImporter.h"
#include "Clutch/Scene.h"
#include "Clutch/Camera.h"
#include "Clutch/Vertex.h"
#include "glm/gtc/type_ptr.hpp"
#include <cstring>
#include <unordered_map>
#include "stb_image.h"

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

namespace Clutch::GltfImporter {

	namespace {

		std::string directoryOf(const std::string& path)
		{
			size_t slash = path.find_last_of("/\\");
			return slash == std::string::npos ? std::string() : path.substr(0, slash + 1);
		}

		// Decodes a glTF image (packed in a .glb, a base64 data URI, or a file next to the .gltf)
		// into a Clutch texture. Returns nullptr if it can't be read.
		VulkanTexture* loadImage(Scene* scene, const cgltf_image* image, const std::string& baseDirectory, const cgltf_options& options)
		{
			int width = 0, height = 0, channels = 0;
			stbi_uc* pixels = nullptr;

			if (image->buffer_view)
			{
				// Embedded in the binary buffer (the usual case for .glb)
				const uint8_t* bytes = cgltf_buffer_view_data(image->buffer_view);
				if (bytes)
					pixels = stbi_load_from_memory(bytes, static_cast<int>(image->buffer_view->size), &width, &height, &channels, STBI_rgb_alpha);
			}
			else if (image->uri && std::strncmp(image->uri, "data:", 5) == 0)
			{
				// Base64 data URI inside a .gltf
				const char* comma = std::strchr(image->uri, ',');
				if (comma && std::strstr(image->uri, ";base64,"))
				{
					size_t encodedLength = std::strlen(comma + 1);
					size_t decodedSize = encodedLength * 3 / 4;
					while (encodedLength > 0 && comma[encodedLength] == '=') { decodedSize--; encodedLength--; }
					void* decoded = nullptr;
					if (cgltf_load_buffer_base64(&options, decodedSize, comma + 1, &decoded) == cgltf_result_success)
					{
						pixels = stbi_load_from_memory(static_cast<const stbi_uc*>(decoded), static_cast<int>(decodedSize), &width, &height, &channels, STBI_rgb_alpha);
						std::free(decoded);
					}
				}
			}
			else if (image->uri)
			{
				// Separate file next to the .gltf (URIs can contain %20 etc.)
				std::string uri = image->uri;
				uri.resize(cgltf_decode_uri(uri.data()));
				std::string path = baseDirectory + uri;
				pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
			}

			if (!pixels)
			{
				CT_WARN("glTF: couldn't load image '{0}'", image->uri ? image->uri : (image->name ? image->name : "embedded"));
				return nullptr;
			}

			std::vector<uint8_t> rgba(pixels, pixels + static_cast<size_t>(width) * height * 4);
			stbi_image_free(pixels);
			return scene->createTexture(static_cast<uint32_t>(width), static_cast<uint32_t>(height), std::move(rgba));
		}

		// Converts a glTF / Blender material to Clutch's (the base color texture is handled separately)
		Material convertMaterial(const cgltf_material* material, bool& isEmissive)
		{
			Material result;
			isEmissive = false;
			if (!material)
				return result;

			if (material->has_pbr_metallic_roughness)
			{
				const cgltf_pbr_metallic_roughness& pbr = material->pbr_metallic_roughness;
				result.baseColor = glm::vec3(pbr.base_color_factor[0], pbr.base_color_factor[1], pbr.base_color_factor[2]);
				result.metallic = pbr.metallic_factor;
				result.roughness = pbr.roughness_factor;
			}
			if (material->has_transmission)
				result.transmission = material->transmission.transmission_factor;
			if (material->has_ior)
				result.ior = material->ior.ior;

			// Emission: Clutch draws emissive objects as flat glowing color, using baseColor as the glow color
			glm::vec3 emission(material->emissive_factor[0], material->emissive_factor[1], material->emissive_factor[2]);
			if (material->has_emissive_strength)
				emission *= material->emissive_strength.emissive_strength;
			if (glm::max(emission.r, glm::max(emission.g, emission.b)) > 0.0f)
			{
				isEmissive = true;
				result.baseColor = glm::clamp(emission, glm::vec3(0.0f), glm::vec3(1.0f));
			}
			return result;
		}

		const cgltf_accessor* findAttribute(const cgltf_primitive& primitive, cgltf_attribute_type type, int index = 0)
		{
			for (cgltf_size i = 0; i < primitive.attributes_count; i++)
			{
				if (primitive.attributes[i].type == type && primitive.attributes[i].index == index)
					return primitive.attributes[i].data;
			}
			return nullptr;
		}

		// Reads one triangle primitive into Clutch vertices/indices. Returns false if it isn't triangles.
		bool readPrimitive(const cgltf_primitive& primitive, std::vector<Vertex>& vertices, std::vector<uint32_t>& indices)
		{
			if (primitive.type != cgltf_primitive_type_triangles)
				return false;

			const cgltf_accessor* positions = findAttribute(primitive, cgltf_attribute_type_position);
			if (!positions)
				return false;
			const cgltf_accessor* normals = findAttribute(primitive, cgltf_attribute_type_normal);
			const cgltf_accessor* uvs = findAttribute(primitive, cgltf_attribute_type_texcoord, 0);

			vertices.resize(positions->count);
			for (cgltf_size i = 0; i < positions->count; i++)
			{
				Vertex& v = vertices[i];
				v.position = glm::vec3(0.0f);
				v.normal = glm::vec3(0.0f, 1.0f, 0.0f);
				v.color = glm::vec3(1.0f);
				v.uv = glm::vec2(0.0f);
				cgltf_accessor_read_float(positions, i, glm::value_ptr(v.position), 3);
				if (normals)
					cgltf_accessor_read_float(normals, i, glm::value_ptr(v.normal), 3);
				// glTF UVs have (0,0) at the top-left of the image, same as Vulkan, so no flip
				if (uvs)
					cgltf_accessor_read_float(uvs, i, glm::value_ptr(v.uv), 2);
			}

			if (primitive.indices)
			{
				indices.resize(primitive.indices->count);
				for (cgltf_size i = 0; i < primitive.indices->count; i++)
					indices[i] = static_cast<uint32_t>(cgltf_accessor_read_index(primitive.indices, i));
			}
			else
			{
				indices.resize(vertices.size());
				for (size_t i = 0; i < indices.size(); i++)
					indices[i] = static_cast<uint32_t>(i);
			}

			// No normals in the file: smooth normals from the triangles (each face weighted by its area)
			if (!normals)
			{
				for (Vertex& v : vertices)
					v.normal = glm::vec3(0.0f);
				for (size_t i = 0; i + 2 < indices.size(); i += 3)
				{
					Vertex& a = vertices[indices[i]];
					Vertex& b = vertices[indices[i + 1]];
					Vertex& c = vertices[indices[i + 2]];
					glm::vec3 faceNormal = glm::cross(b.position - a.position, c.position - a.position);
					a.normal += faceNormal;
					b.normal += faceNormal;
					c.normal += faceNormal;
				}
				for (Vertex& v : vertices)
					v.normal = glm::length(v.normal) > 0.0f ? glm::normalize(v.normal) : glm::vec3(0.0f, 1.0f, 0.0f);
			}
			return true;
		}

		glm::mat4 worldMatrix(const cgltf_node* node)
		{
			float m[16];
			cgltf_node_transform_world(node, m); // includes every parent's transform
			return glm::make_mat4(m);              // both are column-major
		}

		std::string nodeName(const cgltf_node* node, size_t index)
		{
			if (node->name && node->name[0])
				return node->name;
			if (node->mesh && node->mesh->name && node->mesh->name[0])
				return node->mesh->name;
			return "Node " + std::to_string(index);
		}

	}

	ImportResult Import(Scene* scene, Camera* camera, const std::string& filePath, const ImportOptions& options)
	{
		ImportResult result;

		cgltf_options parseOptions{};
		cgltf_data* data = nullptr;
		if (cgltf_parse_file(&parseOptions, filePath.c_str(), &data) != cgltf_result_success)
		{
			CT_ERROR("glTF: couldn't read '{0}'", filePath);
			return result;
		}
		if (cgltf_load_buffers(&parseOptions, data, filePath.c_str()) != cgltf_result_success)
		{
			CT_ERROR("glTF: couldn't load the binary data for '{0}' (missing .bin file?)", filePath);
			cgltf_free(data);
			return result;
		}

		const std::string baseDirectory = directoryOf(filePath);
		std::unordered_map<const cgltf_image*, VulkanTexture*> textureCache; // each image is loaded once

		// Lights are collected first so their brightness can be normalized together
		struct PendingLight { bool directional; glm::vec3 positionOrDirection; glm::vec3 color; float intensity; };
		std::vector<PendingLight> pendingLights;
		bool cameraSet = false;

		// Only nodes that belong to the active scene (Blender exports one scene per file by default)
		const cgltf_scene* activeScene = data->scene ? data->scene : (data->scenes_count > 0 ? &data->scenes[0] : nullptr);
		std::vector<const cgltf_node*> stack;
		if (activeScene)
		{
			for (cgltf_size i = 0; i < activeScene->nodes_count; i++)
				stack.push_back(activeScene->nodes[i]);
		}
		else
		{
			for (cgltf_size i = 0; i < data->nodes_count; i++)
				if (!data->nodes[i].parent)
					stack.push_back(&data->nodes[i]);
		}

		while (!stack.empty())
		{
			const cgltf_node* node = stack.back();
			stack.pop_back();
			for (cgltf_size c = 0; c < node->children_count; c++)
				stack.push_back(node->children[c]);

			glm::mat4 world = worldMatrix(node);
			size_t nodeIndex = static_cast<size_t>(node - data->nodes);

			// ---------------------------------------------------------------- meshes
			if (node->mesh)
			{
				// A Blender object with several materials becomes one glTF mesh with several primitives;
				// each primitive becomes its own Clutch object
				for (cgltf_size p = 0; p < node->mesh->primitives_count; p++)
				{
					const cgltf_primitive& primitive = node->mesh->primitives[p];
					std::vector<Vertex> vertices;
					std::vector<uint32_t> indices;
					if (!readPrimitive(primitive, vertices, indices) || indices.size() < 3)
					{
						CT_WARN("glTF: skipped a non-triangle primitive in '{0}'", nodeName(node, nodeIndex));
						continue;
					}

					bool isEmissive = false;
					Material material = convertMaterial(primitive.material, isEmissive);

					VulkanTexture* texture = nullptr;
					if (primitive.material && primitive.material->has_pbr_metallic_roughness)
					{
						const cgltf_texture* baseColorTexture = primitive.material->pbr_metallic_roughness.base_color_texture.texture;
						if (baseColorTexture && baseColorTexture->image)
						{
							auto cached = textureCache.find(baseColorTexture->image);
							if (cached != textureCache.end())
							{
								texture = cached->second;
							}
							else
							{
								texture = loadImage(scene, baseColorTexture->image, baseDirectory, parseOptions);
								textureCache[baseColorTexture->image] = texture;
								if (texture)
									result.textures++;
							}
						}
					}

					SceneObject* object = scene->addSceneObject(std::move(vertices), std::move(indices), world, texture, isEmissive);
					object->setMaterial(material);
					std::string name = nodeName(node, nodeIndex);
					if (node->mesh->primitives_count > 1 && primitive.material && primitive.material->name)
						name += " (" + std::string(primitive.material->name) + ")";
					object->setName(name);
					result.objects++;
				}
			}

			// ---------------------------------------------------------------- lights
			// glTF lights shine down their node's local -Z axis
			if (node->light && options.importLights)
			{
				const cgltf_light* light = node->light;
				glm::vec3 color(light->color[0], light->color[1], light->color[2]);
				if (light->type == cgltf_light_type_directional)
				{
					glm::vec3 direction = glm::normalize(glm::vec3(world * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
					pendingLights.push_back({ true, direction, color, light->intensity });
				}
				else
				{
					if (light->type == cgltf_light_type_spot)
						CT_WARN("glTF: spot light '{0}' imported as a point light", light->name ? light->name : "");
					pendingLights.push_back({ false, glm::vec3(world[3]), color, light->intensity });
				}
			}

			// ---------------------------------------------------------------- camera
			if (node->camera && camera && options.importCamera && !cameraSet)
			{
				glm::vec3 position(world[3]);
				glm::vec3 forward = glm::normalize(glm::vec3(world * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
				camera->setPosition(position);
				camera->setYaw(glm::degrees(std::atan2(forward.z, forward.x)));
				camera->setPitch(glm::degrees(std::asin(glm::clamp(forward.y, -1.0f, 1.0f))));
				if (node->camera->type == cgltf_camera_type_perspective)
					camera->setFov(glm::degrees(node->camera->data.perspective.yfov));
				cameraSet = true;
				result.camera = true;
			}
		}

		// Normalize light brightness (see ImportOptions)
		float brightestPoint = 0.0f, brightestSun = 0.0f;
		for (const PendingLight& light : pendingLights)
		{
			if (light.directional)
				brightestSun = std::max(brightestSun, light.intensity);
			else
				brightestPoint = std::max(brightestPoint, light.intensity);
		}
		for (const PendingLight& light : pendingLights)
		{
			if (light.directional)
			{
				float scale = brightestSun > 0.0f ? options.sunBrightness * light.intensity / brightestSun : options.sunBrightness;
				scene->addDirectionalLight(light.positionOrDirection, light.color * scale);
			}
			else
			{
				float scale = brightestPoint > 0.0f ? options.pointLightBrightness * light.intensity / brightestPoint : options.pointLightBrightness;
				scene->addPointLight(light.positionOrDirection, light.color * scale);
			}
			result.lights++;
		}
		if (scene->getLights().size() > 4)
			CT_WARN("glTF: the scene now has {0} lights but Clutch only uses the first 4", scene->getLights().size());

		cgltf_free(data);
		result.success = true;
		CT_INFO("glTF: imported '{0}': {1} objects, {2} textures, {3} lights{4}",
			filePath, result.objects, result.textures, result.lights, result.camera ? ", camera" : "");
		return result;
	}

}
