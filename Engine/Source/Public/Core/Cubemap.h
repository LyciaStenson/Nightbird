#pragma once

#include "Core/Reflection.h"
#include "Core/TextureFormat.h"

#include <vector>

namespace Nightbird::Core
{
	enum class TextureFormat : uint32_t;

	class NB_API Cubemap : public Object
	{
	public:
		NB_TYPE()
		Cubemap(uint32_t faceSize, TextureFormat format, std::vector<uint8_t> data);

		uint32_t GetFaceSize() const;

		TextureFormat GetFormat() const;
		const std::vector<uint8_t>& GetData() const;
		void DiscardData();
		bool HasData() const;

	private:
		uint32_t m_FaceSize;

		TextureFormat m_Format;
		std::vector<uint8_t> m_Data;
	};
}
