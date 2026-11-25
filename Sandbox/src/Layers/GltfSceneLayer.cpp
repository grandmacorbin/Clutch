#include "GltfSceneLayer.h"
#include "Clutch/GltfImporter.h"
#include "Clutch/Scene.h"
#include "Clutch/Camera.h"

void GltfSceneLayer::OnAttach()
{
	Clutch::Window& window = Clutch::Application::Get().GetWindow();
	Clutch::Scene* scene = window.GetScene();

	// A soft evening sky for anything the scene doesn't cover (seen in reflections and through glass)
	scene->setSkyColors(glm::vec3(0.55f, 0.6f, 0.7f), glm::vec3(0.15f, 0.25f, 0.45f));
	scene->setStarIntensity(0.0f);
	window.SetGridVisible(false);

	Clutch::GltfImporter::ImportResult result = Clutch::GltfImporter::Import(scene, window.GetCamera(), m_FilePath);
	if (!result.success)
		return;

	// No lights in the file: add a sun so the scene isn't black
	if (result.lights == 0)
		scene->addDirectionalLight(glm::normalize(glm::vec3(-0.4f, -1.0f, -0.3f)), glm::vec3(1.0f));
}
