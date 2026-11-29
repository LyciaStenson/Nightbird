#include "Import/TextCubemapImporter.h"

#include "Core/Cubemap.h"
#include "Core/Texture.h"
#include "Core/Log.h"

#include <toml.hpp>

#include <memory>
#include <array>
#include <algorithm>
#include <vector>

namespace Nightbird::Editor
{
	static constexpr const char* s_FaceKeys[6] = { "pos_x", "neg_x", "pos_y", "neg_y", "pos_z", "neg_z" };

	static void Rotate180(std::vector<uint8_t>& data, size_t faceIndex, uint32_t faceSize, uint32_t bytesPerPixel)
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

	bool TextCubemapImporter::SupportsExtension(const std::string& extension) const
	{
		return extension == ".ntcubemap";
	}

	std::optional<AssetInfo> TextCubemapImporter::ReadEmbeddedAssetInfo(const std::filesystem::path& path) const
	{
		if (!std::filesystem::exists(path))
		{
			Core::Log::Error("TextCubemapImporter: File not found: " + path.string());
			return std::nullopt;
		}

		toml::parse_result tomlResult = toml::parse_file(path.string());
		if (!tomlResult)
		{
			Core::Log::Error("TextCubemapImporter: Failed to parse: " + path.string());
			return std::nullopt;
		}

		toml::table& document = tomlResult.table();

		std::string cubemapUUIDString = document["cubemap"]["uuid"].value_or(std::string{});
		auto cubemapUUID = uuids::uuid::from_string(cubemapUUIDString);
		if (!cubemapUUID)
		{
			Core::Log::Error("TextCubemapImporter: Invalid cubemap UUID in: " + path.string());
			return std::nullopt;
		}

		AssetInfo assetInfo;
		assetInfo.uuid = *cubemapUUID;
		assetInfo.importer = GetName();
		assetInfo.path = path;

		auto facesTable = document["faces"];
		for (const char* key : s_FaceKeys)
		{
			auto value = facesTable[key].value<std::string>();
			if (value)
				assetInfo.tags[key] = *value;
			else
				assetInfo.tags[key] = {};
		}

		return assetInfo;
	}

	CubemapReadResult TextCubemapImporter::Load(const AssetInfo& assetInfo, ImportManager* importManager)
	{
		CubemapReadResult result;

		if (!importManager)
		{
			Core::Log::Error("TextCubemapImporter: ImportManager is null");
			return result;
		}

		static constexpr const char* faceNames[6] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};

		std::array<uuids::uuid, 6> faceUUIDs;
		for (int i = 0; i < 6; ++i)
		{
			auto it = assetInfo.tags.find(s_FaceKeys[i]);
			if (it == assetInfo.tags.end() || it->second.empty())
			{
				Core::Log::Error("TextCubemapImporter: Missing face " + std::string(faceNames[i]) + " in cubemap: " + assetInfo.path.string());
				return result;
			}

			auto uuid = uuids::uuid::from_string(it->second);
			if (!uuid)
			{
				Core::Log::Error("TextCubemapImporter: Invalid face UUID for " + std::string(faceNames[i]));
				return result;
			}

			faceUUIDs[i] = *uuid;
		}

		std::array<std::shared_ptr<Core::Texture>, 6> textures;
		for (int i = 0; i < 6; ++i)
		{
			auto texture = importManager->Load<Core::Texture>(faceUUIDs[i]);
			if (!texture)
			{
				Core::Log::Error("TextCubemapImporter: Failed to load face " + std::string(faceNames[i]));
				return result;
			}
			textures[i] = texture;
		}

		const Core::TextureFormat format = textures[0]->GetFormat();

		if (Core::IsCompressed(format))
		{
			Core::Log::Error("TextCubemapImporter: Compressed texture formats are not supported in: " + assetInfo.path.string());
			return result;
		}

		const uint32_t bytesPerPixel = Core::BytesPerPixel(format);
		const uint32_t faceSize = textures[0]->GetWidth();
		const size_t faceBytes = size_t(faceSize) * faceSize * bytesPerPixel;

		for (int i = 1; i < 6; ++i)
		{
			const uint32_t width = textures[i]->GetWidth();
			const uint32_t height = textures[i]->GetHeight();

			if (width != height || width != faceSize)
			{
				Core::Log::Error("TextCubemapImporter: Face " + std::string(faceNames[i]) + " is " + std::to_string(width) + "x" + std::to_string(height) + ", expected " + std::to_string(faceSize) + "x" + std::to_string(faceSize));
				return result;
			}

			if (textures[i]->GetFormat() != format)
			{
				Core::Log::Error("TextCubemapImporter: Face " + std::string(faceNames[i]) + " format differs from +X face in: " + assetInfo.path.string());
				return result;
			}

			if (textures[i]->GetData().size() != faceBytes)
			{
				Core::Log::Error("TextCubemapImporter: Face " + std::string(faceNames[i]) + " has unexpected data size in: " + assetInfo.path.string());
				return result;
			}
		}

		std::vector<uint8_t> data;
		data.reserve(faceSize * faceSize * 4 * 6);
		for (int i = 0; i < 6; ++i)
		{
			const auto& faceData = textures[i]->GetData();
			data.insert(data.end(), faceData.begin(), faceData.end());
		}

		Rotate180(data, 2, faceSize, bytesPerPixel); // +Y
		Rotate180(data, 3, faceSize, bytesPerPixel); // -Y

		result.uuid = assetInfo.uuid;
		result.cubemap = std::make_shared<Core::Cubemap>(faceSize, format, std::move(data));

		return result;
	}
}
