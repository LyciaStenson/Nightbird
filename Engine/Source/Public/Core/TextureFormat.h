#pragma once

#include <cstdint>

namespace Nightbird::Core
{
	enum class TextureFormat : uint32_t
	{
		RGBA8 = 0,
		RGBA32F = 1,
		T3X = 2
	};
}
