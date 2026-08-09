#include "ctpch.h"
#include "WindowsInput.h"
#include "Clutch/Application.h"


namespace Clutch {

	Input* Input::s_Instance = new WindowsInput();

	Input* Input::Create()
	{
		return new WindowsInput();
	}

	bool WindowsInput::IsKeyPressedImpl(int keycode)
	{
		auto window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
		return glfwGetKey(window, keycode) == GLFW_PRESS;
	}

	void WindowsInput::SetCursorDisabledImpl(bool disabled)
	{
		auto window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
		glfwSetInputMode(window, GLFW_CURSOR, disabled ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
	}


}