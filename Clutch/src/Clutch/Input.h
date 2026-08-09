#pragma once
#include "Clutch/Core.h"
#include "Clutch/Input.h"
#include "Clutch/KeyCodes.h"

namespace Clutch {

	class CLUTCH_API Input {
	public:
		static bool IsKeyPressed(int keycode) { return s_Instance->IsKeyPressedImpl(keycode); }

		static void SetCursorDisable(bool disabled) { s_Instance->SetCursorDisabledImpl(disabled); }

		static Input* Create();

	protected:
		virtual bool IsKeyPressedImpl(int keycode) = 0;
		virtual void SetCursorDisabledImpl(bool disabled) = 0;

	private:
		static Input* s_Instance;
	};


}