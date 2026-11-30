#pragma once

#include "Cook/Target.h"
#include "Cook/Endianness.h"
#include "Import/AssetInfo.h"

#include "Core/TextureFormat.h"

#include <uuid.h>

#include <filesystem>
#include <vector>

namespace Nightbird::Core
{
	class AssetManager;
	enum class TextureFormat : uint32_t;
}

namespace Nightbird::Editor
{
	class CubemapCooker
	{
	public:
		void Cook(const AssetInfo& assetInfo, const std::filesystem::path& outputDir, Core::AssetManager& assetManager, CookTarget target, Endianness endianness);

	private:
		struct CookedCubemap
		{
			Core::TextureFormat format = Core::TextureFormat::RGBA8;
			uint32_t faceSize = 0;
			std::vector<uint8_t> data;
		};

		static CookedCubemap GatherFaces(const AssetInfo& assetInfo, Core::AssetManager& assetManager);

		std::vector<uint8_t> CookRGBA8(const AssetInfo& assetInfo, Core::AssetManager& assetManager);
	};
}
