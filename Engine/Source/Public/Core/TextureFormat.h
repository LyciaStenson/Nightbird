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

	constexpr bool IsCompressed(TextureFormat format)
	{
		return format == TextureFormat::T3X;
	}

	constexpr uint32_t BytesPerPixel(TextureFormat format)
	{
		switch (format)
		{
			case TextureFormat::RGBA8:
				return 4;
			case TextureFormat::RGBA32F:
				return 16;
			case TextureFormat::T3X:
				return 0;
		}
		return 0;
	}
}
