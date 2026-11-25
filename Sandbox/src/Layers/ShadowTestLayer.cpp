#include "ShadowTestLayer.h"
#include "Clutch/ModelLoader.h"
#include "Clutch/Camera.h"
#include "glm/gtc/matrix_transform.hpp"

namespace {

	// Unit cube centered on the origin (-0.5..0.5). 4 vertices per face so each face gets a flat normal.
	void makeCube(std::vector<Clutch::Vertex>& vertices, std::vector<uint32_t>& indices)
	{
		const glm::vec3 normals[6] = {
			{ 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }
		};

		for (const glm::vec3& n : normals)
		{
			// Two axes perpendicular to the normal span the face
			glm::vec3 u = (n.y != 0.0f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
			glm::vec3 v = glm::cross(n, u);

			uint32_t base = static_cast<uint32_t>(vertices.size());
			const glm::vec2 corners[4] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
			for (const glm::vec2& c : corners)
			{
				glm::vec3 pos = 0.5f * (n + c.x * u + c.y * v);
				vertices.push_back({ pos, n, glm::vec3(1.0f), (c + 1.0f) * 0.5f });
			}
			indices.insert(indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
		}
	}

	glm::mat4 box(glm::vec3 position, glm::vec3 size, float yRotationDegrees = 0.0f)
	{
		glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
		m = glm::rotate(m, glm::radians(yRotationDegrees), glm::vec3(0, 1, 0));
		return glm::scale(m, size);
	}

}

void ShadowTestLayer::OnAttach()
{
	Clutch::Scene* scene = Clutch::Application::Get().GetWindow().GetScene();
	scene->setSkyColors(glm::vec3(0.05f, 0.05f, 0.08f), glm::vec3(0.01f, 0.01f, 0.02f));
	scene->setStarIntensity(0.6f);

	Clutch::Camera* camera = Clutch::Application::Get().GetWindow().GetCamera();
	camera->setPosition(glm::vec3(0.0f, 6.0f, 12.0f));
	camera->setYaw(-90.0f);
	camera->setPitch(-25.0f);

	// Floor
	// Floor: polished, half-metallic so it clearly mirrors the scene
	Clutch::MeshData floorMesh = Clutch::ModelLoader::Load("assets/models/floor.obj");
	Clutch::SceneObject* floor = scene->addSceneObject(floorMesh.vertices, floorMesh.indices,
		glm::scale(glm::mat4(1.0f), glm::vec3(0.1f)));
	floor->setMaterial({ .baseColor = glm::vec3(0.5f), .metallic = 0.5f, .roughness = 0.1f });
	floor->setPickable(false);

	std::vector<Clutch::Vertex> cubeVerts;
	std::vector<uint32_t> cubeIndices;
	makeCube(cubeVerts, cubeIndices);

	// Tall center pillar: long shadows from every light
	scene->addSceneObject(cubeVerts, cubeIndices, box({ 0.0f, 1.5f, 0.0f }, { 0.6f, 3.0f, 0.6f }));

	// Ring of smaller blocks at different heights and angles
	scene->addSceneObject(cubeVerts, cubeIndices, box({ 2.2f, 0.5f, 1.0f }, { 1.0f, 1.0f, 1.0f }, 30.0f));
	scene->addSceneObject(cubeVerts, cubeIndices, box({ -2.0f, 0.75f, 1.5f }, { 0.5f, 1.5f, 0.5f }, 15.0f));
	scene->addSceneObject(cubeVerts, cubeIndices, box({ -1.5f, 0.35f, -2.2f }, { 1.6f, 0.7f, 0.6f }, -20.0f));
	scene->addSceneObject(cubeVerts, cubeIndices, box({ 1.8f, 0.9f, -1.8f }, { 0.4f, 1.8f, 0.4f }));

	// Raised thin plank: its shadow should be detached from the plank (shadow maps tend to struggle with thin geometry)
	scene->addSceneObject(cubeVerts, cubeIndices, box({ 0.0f, 1.2f, 3.0f }, { 2.5f, 0.08f, 0.6f }));
	scene->addSceneObject(cubeVerts, cubeIndices, box({ -1.1f, 0.6f, 3.0f }, { 0.1f, 1.2f, 0.1f }));
	scene->addSceneObject(cubeVerts, cubeIndices, box({ 1.1f, 0.6f, 3.0f }, { 0.1f, 1.2f, 0.1f }));

	// Spheres
	Clutch::MeshData sphereMesh = Clutch::ModelLoader::Load("assets/models/Sphere.obj");
	Clutch::VulkanTexture* eightBall = scene->loadTexture("assets/textures/Ball8.jpg");
	scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(3.5f, 0.5f, 2.5f)), glm::vec3(0.5f)), eightBall);
	m_BobbingSphere = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-3.5f, 1.0f, -0.5f)), glm::vec3(0.6f)));

	// Material showcase spheres
	Clutch::SceneObject* chrome = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-0.9f, 0.7f, -4.0f)), glm::vec3(0.7f)));
	chrome->setMaterial({ .baseColor = glm::vec3(0.95f), .metallic = 1.0f, .roughness = 0.0f });

	Clutch::SceneObject* gold = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.9f, 0.6f, -4.2f)), glm::vec3(0.6f)));
	gold->setMaterial({ .baseColor = glm::vec3(1.0f, 0.77f, 0.34f), .metallic = 1.0f, .roughness = 0.15f });

	Clutch::SceneObject* plastic = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(3.2f, 0.45f, -0.6f)), glm::vec3(0.45f)));
	plastic->setMaterial({ .baseColor = glm::vec3(0.8f, 0.1f, 0.1f), .metallic = 0.0f, .roughness = 0.05f });

	// Textured globe beside the chrome sphere: its texture should show up in the chrome and the floor
	Clutch::VulkanTexture* earthTexture = scene->loadTexture("assets/textures/Earth.jpg");
	Clutch::SceneObject* earth = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-2.6f, 0.9f, -3.6f)), glm::vec3(0.9f)), earthTexture);
	earth->setMaterial({ .roughness = 0.6f });

	// Three colored point lights, each with a small emissive sphere showing where it is.
	// Emissive objects use EMISSIVE_MASK in the TLAS, so the gizmos don't block shadow rays.
	struct LightDesc { glm::vec3 color; float radius, height, speed, phase; };
	const LightDesc lights[] = {
		{ { 1.0f, 0.25f, 0.2f }, 4.5f, 3.0f,  0.35f, 0.0f },
		{ { 0.2f, 0.5f, 1.0f },  4.5f, 3.5f,  0.35f, 2.094f },
		{ { 0.3f, 1.0f, 0.35f }, 4.5f, 2.5f,  0.35f, 4.189f },
	};

	for (const LightDesc& desc : lights)
	{
		Clutch::Light* light = scene->addPointLight(glm::vec3(0.0f), desc.color);
		Clutch::SceneObject* gizmo = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices, glm::mat4(1.0f), nullptr, true);
		m_Lights.push_back({ light, gizmo, desc.radius, desc.height, desc.speed, desc.phase });
	}

	OnUpdate(0.0f);
}

void ShadowTestLayer::OnUpdate(float deltaTime)
{
	m_ElapsedTime += deltaTime;

	for (const OrbitingLight& orbit : m_Lights)
	{
		float angle = m_ElapsedTime * orbit.speed + orbit.phase;
		glm::vec3 pos(cos(angle) * orbit.radius, orbit.height, sin(angle) * orbit.radius);

		orbit.light->position = pos;
		orbit.gizmo->setTransformMatrix(glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(0.15f)));
	}

	float bob = 1.0f + 0.6f * sin(m_ElapsedTime * 1.5f);
	m_BobbingSphere->setTransformMatrix(
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-3.5f, bob, -0.5f)), glm::vec3(0.6f)));
}
