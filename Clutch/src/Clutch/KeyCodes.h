#pragma once
#include "GLFW/glfw3.h"

namespace Clutch::Key {

	enum : int {
		W = GLFW_KEY_W,
		A = GLFW_KEY_A,
		S = GLFW_KEY_S,
		D = GLFW_KEY_D,
		H = GLFW_KEY_H,
		SPACE = GLFW_KEY_SPACE,
		CTRL = GLFW_KEY_LEFT_CONTROL,
		SHIFT = GLFW_KEY_LEFT_SHIFT,
		ESCAPE = GLFW_KEY_ESCAPE
	};


}


namespace Clutch::Mouse {

	enum : int {
		ButtonLeft = GLFW_MOUSE_BUTTON_LEFT,
		ButtonRight = GLFW_MOUSE_BUTTON_RIGHT,
		ButtonMiddle = GLFW_MOUSE_BUTTON_MIDDLE,
	};

}

