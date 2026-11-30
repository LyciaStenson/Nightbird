#pragma once

#include <algorithm>
#include <vector>
#include <cstdint>

namespace Nightbird::Editor
{
	inline void Rotate180(std::vector<uint8_t>& data, size_t faceIndex, uint32_t faceSize, uint32_t bytesPerPixel)
	{
		const size_t pixelCount = size_t(faceSize) * faceSize;
		uint8_t* face = data.data() + faceIndex * pixelCount * bytesPerPixel;
		for (size_t i = 0; i < pixelCount / 2; ++i)
		{
			uint8_t* a = face + i * bytesPerPixel;
			uint8_t* b = face + (pixelCount - 1 - i) * bytesPerPixel;
			std::swap_ranges(a, a + bytesPerPixel, b);
		}
	}
}
