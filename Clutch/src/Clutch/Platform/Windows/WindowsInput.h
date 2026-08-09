#pragma once
#include "Clutch/Core.h"
#include "Clutch/Input.h"
#include "GLFW/glfw3.h"

namespace Clutch {

	class CLUTCH_API WindowsInput : public Input
	{
	public:

	protected:
		bool IsKeyPressedImpl(int keycode) override;
		void SetCursorDisabledImpl(bool disabled) override;

	private:

	};

}


