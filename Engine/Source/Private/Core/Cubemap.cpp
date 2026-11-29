#include "Core/Cubemap.h"

#include "Core/Log.h"

NB_REFLECT_NO_FIELDS(Nightbird::Core::Cubemap, NB_NO_PARENT, NB_NO_FACTORY)

namespace Nightbird::Core
{
	Cubemap::Cubemap(uint32_t faceSize, TextureFormat format, std::vector<uint8_t> data)
		: m_FaceSize(faceSize), m_Format(format), m_Data(std::move(data))
	{
		if (!IsCompressed(format))
		{
			const size_t expected = size_t(faceSize) * faceSize * BytesPerPixel(format) * 6;
			if (m_Data.size() != expected)
			{
				Log::Error("Cubemap: data size mismatch");
				m_Data.clear();
			}
		}
	}

	uint32_t Cubemap::GetFaceSize() const
	{
		return m_FaceSize;
	}

	TextureFormat Cubemap::GetFormat() const
	{
		return m_Format;
	}

	const std::vector<uint8_t>& Cubemap::GetData() const
	{
		return m_Data;
	}

	void Cubemap::DiscardData()
	{
		m_Data.clear();
		m_Data.shrink_to_fit();
	}

	bool Cubemap::HasData() const
	{
		return !m_Data.empty();
	}
}
