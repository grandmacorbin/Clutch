#include "SceneLayer.h"
#include "Clutch/ModelLoader.h"
#include "glm/gtc/matrix_transform.hpp"


void SceneLayer::OnAttach()
{
	Clutch::Scene* scene = Clutch::Application::Get().GetWindow().GetScene();
	Clutch::MeshData mesh = Clutch::ModelLoader::Load("assets/models/monk.obj");


	scene->addSceneObject(mesh.vertices, mesh.indices,
		glm::mat4(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 3.0f, 0.0f)))
	);
}