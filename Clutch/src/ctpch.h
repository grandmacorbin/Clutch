#pragma once

#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include <iostream>
#include <memory>
#include <utility>
#include <algorithm>
#include <functional>

#include <string>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <type_traits>
#include <ranges>
#include <limits>
#include <chrono>

#include "Clutch/Log.h"

#ifdef CT_PLATFORM_WINDOWS
	#include <Windows.h>
#endif