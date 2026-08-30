#pragma once
#include "glm/glm.hpp"

namespace Clutch {

	enum class lightType {
		point,
		directional
	};

	struct Light 
	{
		Light(lightType type, glm::vec3 pos, glm::vec3 direction, glm::vec3 color) : type(type), position(pos), direction(direction), color(color) {}

		lightType type;
		glm::vec3 position;
		glm::vec3 direction;
		glm::vec3 color;
	};

}