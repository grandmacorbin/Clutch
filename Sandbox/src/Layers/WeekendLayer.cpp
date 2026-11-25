#include "WeekendLayer.h"
#include "Clutch/ModelLoader.h"
#include "Clutch/Camera.h"
#include "glm/gtc/matrix_transform.hpp"
#include <random>

namespace {

	// Fixed seed so the scene looks the same every run
	std::mt19937 rng(1337);

	float randomFloat(float min = 0.0f, float max = 1.0f)
	{
		return std::uniform_real_distribution<float>(min, max)(rng);
	}

	glm::vec3 randomColor(float min = 0.0f, float max = 1.0f)
	{
		return glm::vec3(randomFloat(min, max), randomFloat(min, max), randomFloat(min, max));
	}

	// The book's materials mapped onto Clutch::Material.
	// Lambertian -> non-metal, fully rough. Metal -> metallic, book "fuzz" used as roughness.
	// Dielectric -> fully transmissive with the book's refraction index of 1.5.
	Clutch::Material lambertian(glm::vec3 albedo) { return { .baseColor = albedo, .metallic = 0.0f, .roughness = 1.0f }; }
	Clutch::Material metal(glm::vec3 albedo, float fuzz) { return { .baseColor = albedo, .metallic = 1.0f, .roughness = fuzz }; }
	Clutch::Material glass() { return { .baseColor = glm::vec3(1.0f), .metallic = 0.0f, .roughness = 0.0f, .transmission = 1.0f, .ior = 1.5f }; }

}

void WeekendLayer::OnAttach()
{
	Clutch::Scene* scene = Clutch::Application::Get().GetWindow().GetScene();

	// The book's sky: white at the horizon blending to light blue overhead
	scene->setSkyColors(glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(0.5f, 0.7f, 1.0f));
	scene->setStarIntensity(0.0f);

	// The book has no lights (the sky lights everything). Clutch needs a light for direct shading,
	// so a soft white sun stands in for the sky and gives ray traced shadows.
	scene->addDirectionalLight(glm::normalize(glm::vec3(-0.4f, -1.0f, -0.3f)), glm::vec3(1.0f));

	// Book camera: lookfrom (13, 2, 3), lookat (0, 0, 0)
	Clutch::Camera* camera = Clutch::Application::Get().GetWindow().GetCamera();
	glm::vec3 lookFrom(13.0f, 2.0f, 3.0f);
	glm::vec3 forward = glm::normalize(glm::vec3(0.0f) - lookFrom);
	camera->setPosition(lookFrom);
	camera->setYaw(glm::degrees(atan2(forward.z, forward.x)));
	camera->setPitch(glm::degrees(asin(forward.y)));

	// Ground: the book uses a radius 1000 sphere, a flat plane is the same thing up close
	Clutch::MeshData floorMesh = Clutch::ModelLoader::Load("assets/models/floor.obj");
	Clutch::SceneObject* ground = scene->addSceneObject(floorMesh.vertices, floorMesh.indices,
		glm::scale(glm::mat4(1.0f), glm::vec3(0.5f)));
	ground->setMaterial(lambertian(glm::vec3(0.5f)));
	ground->setPickable(false);

	Clutch::MeshData sphereMesh = Clutch::ModelLoader::Load("assets/models/Sphere.obj");
	auto addSphere = [&](glm::vec3 center, float radius, const Clutch::Material& material)
	{
		Clutch::SceneObject* sphere = scene->addSceneObject(sphereMesh.vertices, sphereMesh.indices,
			glm::scale(glm::translate(glm::mat4(1.0f), center), glm::vec3(radius)));
		sphere->setMaterial(material);
	};

	// Grid of small random spheres, same distribution as the book
	for (int a = -11; a < 11; a++)
	{
		for (int b = -11; b < 11; b++)
		{
			float chooseMaterial = randomFloat();
			glm::vec3 center(a + 0.9f * randomFloat(), 0.2f, b + 0.9f * randomFloat());

			// Keep clear of the big metal sphere
			if (glm::length(center - glm::vec3(4.0f, 0.2f, 0.0f)) <= 0.9f)
				continue;

			if (chooseMaterial < 0.8f)
				addSphere(center, 0.2f, lambertian(randomColor() * randomColor()));
			else if (chooseMaterial < 0.95f)
				addSphere(center, 0.2f, metal(randomColor(0.5f, 1.0f), randomFloat(0.0f, 0.5f)));
			else
				addSphere(center, 0.2f, glass());
		}
	}

	// The three big spheres
	addSphere(glm::vec3(0.0f, 1.0f, 0.0f), 1.0f, glass());
	addSphere(glm::vec3(-4.0f, 1.0f, 0.0f), 1.0f, lambertian(glm::vec3(0.4f, 0.2f, 0.1f)));
	addSphere(glm::vec3(4.0f, 1.0f, 0.0f), 1.0f, metal(glm::vec3(0.7f, 0.6f, 0.5f), 0.0f));
}
