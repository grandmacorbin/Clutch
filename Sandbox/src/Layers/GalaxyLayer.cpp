#include "GalaxyLayer.h"
#include "Clutch/ModelLoader.h"
#include "glm/gtc/matrix_transform.hpp"

void GalaxyLayer::OnAttach()
{
	Clutch::Scene* scene = Clutch::Application::Get().GetWindow().GetScene();

	scene->setSkyColors(glm::vec3(0.02f, 0.02f, 0.04f), glm::vec3(0.0f, 0.0f, 0.01f));
	scene->setStarIntensity(1.0f);

	//scene->addDirectionalLight(glm::normalize(glm::vec3(-0.2f, -1.0f, -0.3f)), glm::vec3(0.05f, 0.05f, 0.08f));

	glm::vec3 sunPos(0.0f, 4.0f, 0.0f);
	scene->addPointLight(sunPos, glm::vec3(1.2f, 1.0f, 0.7f));

	Clutch::MeshData sphereMesh = Clutch::ModelLoader::Load("assets/models/Sphere.obj");

	scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), sunPos), glm::vec3(1.8f)), nullptr, true);

	Clutch::VulkanTexture* earth = scene->loadTexture("assets/textures/Earth.jpg");
	Clutch::VulkanTexture* mercury = scene->loadTexture("assets/textures/mercury.jpg");
	Clutch::VulkanTexture* venus = scene->loadTexture("assets/textures/venus.jpg");
	Clutch::VulkanTexture* mars = scene->loadTexture("assets/textures/mars.jpg");
	Clutch::SceneObject* planet1 = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices, glm::mat4(1.0f), mercury);
	m_OrbitingObjects.push_back({ planet1, sunPos, 4.64f, 2.49f, 0.0f, 0.0f, 0.383f });

	Clutch::SceneObject* planet2 = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices, glm::mat4(1.0f), venus);
	m_OrbitingObjects.push_back({ planet2, sunPos, 8.68f, 0.98f, 1.5f, 0.3f, 0.950f });

	Clutch::SceneObject* planet3 = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices, glm::mat4(1.0f), earth);
	m_OrbitingObjects.push_back({ planet3, sunPos, 12.0f, 0.6f, 3.1f, -0.2f, 1.0f });

	Clutch::SceneObject* planet4 = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices, glm::mat4(1.0f), mars);
	m_OrbitingObjects.push_back({ planet4, sunPos, 18.29f, 0.32f, 4.6f, 0.1f, 0.532f });
}

void GalaxyLayer::OnUpdate(float deltaTime)
{
	m_ElapsedTime += deltaTime;

	for (const auto& orbit : m_OrbitingObjects)
	{
		float angle = m_ElapsedTime * orbit.speed + orbit.phase;
		glm::vec3 pos = orbit.center + glm::vec3(cos(angle) * orbit.radius, orbit.height, sin(angle) * orbit.radius);

		glm::mat4 transform = glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(orbit.scale));
		transform = glm::rotate(transform, angle * -0.8f, glm::vec3(0.0f, 1.0f, 0.0f));
		orbit.object->setTransformMatrix(transform);
	}
}
