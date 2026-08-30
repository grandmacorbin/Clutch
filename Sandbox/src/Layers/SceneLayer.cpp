#include "SceneLayer.h"
#include "Clutch/ModelLoader.h"
#include "glm/gtc/matrix_transform.hpp"


void SceneLayer::OnAttach()
{
	Clutch::Scene* scene = Clutch::Application::Get().GetWindow().GetScene();
	scene->addDirectionalLight(glm::normalize(glm::vec3(-0.3f, -1.0f, 0.0f)), glm::vec3(0.0f, 1.0f, 1.0f));

	scene->addPointLight(glm::vec3(2.0f, 10.0f, 2.0f), glm::vec3(0.0f, 0.2f, 1.0f));

	Clutch::MeshData mesh1 = Clutch::ModelLoader::Load("assets/models/floor.obj");
	scene->addSceneObject(mesh1.vertices, mesh1.indices, glm::mat4(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.2f, 0.0f))));

	Clutch::MeshData mesh2 = Clutch::ModelLoader::Load("assets/models/Sphere.obj");
	
	Clutch::VulkanTexture* EvanFace = scene->loadTexture("assets/textures/Evan.png");
	scene->addSceneObject(mesh2.vertices, mesh2.indices,
		glm::mat4(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 4.0f, 0.0f))), EvanFace);

}