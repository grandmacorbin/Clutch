#include "SceneLayer.h"
#include "Clutch/ModelLoader.h"
#include "glm/gtc/matrix_transform.hpp"

void SceneLayer::OnAttach()
{
	Clutch::Scene* scene = Clutch::Application::Get().GetWindow().GetScene();

	scene->addDirectionalLight(glm::normalize(glm::vec3(-0.3f, -1.0f, 0.0f)), glm::vec3(0.3f, 0.3f, 0.3f));
	scene->addPointLight(glm::vec3(4.0f, 3.0f, 0.0f), glm::vec3(1.0f, 0.3f, 0.1f));
	scene->addPointLight(glm::vec3(-4.0f, 3.0f, 0.0f), glm::vec3(0.1f, 0.4f, 1.0f));
	scene->addPointLight(glm::vec3(0.0f, 3.0f, -4.0f), glm::vec3(0.2f, 1.0f, 0.3f));

	Clutch::MeshData floorMesh = Clutch::ModelLoader::Load("assets/models/floor.obj");
	scene->addSceneObject(floorMesh.vertices, floorMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.01f, 0.0f)), glm::vec3(0.3f, 0.3f, 0.3f)));

	Clutch::MeshData sphereMesh = Clutch::ModelLoader::Load("assets/models/Sphere.obj");
	Clutch::VulkanTexture* eightBall = scene->loadTexture("assets/textures/Ball8.jpg");

	scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 4.0f, 0.0f)), eightBall);

	glm::vec3 orbitCenter(0.0f, 4.0f, 0.0f);

	Clutch::SceneObject* moon1 = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(3.0f, 2.0f, 1.5f)), glm::vec3(0.6f)));
	m_OrbitingObjects.push_back({ moon1, orbitCenter, 2.5f, 1.0f, 0.0f, 1.5f, 0.6f });

	Clutch::SceneObject* moon2 = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-3.0f, 1.5f, -1.0f)), glm::vec3(0.8f)));
	m_OrbitingObjects.push_back({ moon2, orbitCenter, 4.0f, -0.7f, 2.1f, -1.5f, 0.8f });

	Clutch::SceneObject* moon3 = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(1.5f, 1.0f, 3.0f)), glm::vec3(0.4f)));
	m_OrbitingObjects.push_back({ moon3, orbitCenter, 5.5f, 1.4f, 4.2f, 2.5f, 0.4f });
}

void SceneLayer::OnUpdate(float deltaTime)
{
	m_ElapsedTime += deltaTime;

	for (const auto& orbit : m_OrbitingObjects)
	{
		float angle = m_ElapsedTime * orbit.speed + orbit.phase;
		glm::vec3 pos = orbit.center + glm::vec3(cos(angle) * orbit.radius, orbit.height, sin(angle) * orbit.radius);

		glm::mat4 transform = glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(orbit.scale));
		orbit.object->setTransformMatrix(transform);
	}
}
