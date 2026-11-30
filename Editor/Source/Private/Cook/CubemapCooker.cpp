#include "Cook/CubemapCooker.h"

#include "Cook/BinaryWriter.h"

#include "Import/CubemapOrientation.h"

#include "Core/AssetManager.h"
#include "Core/Cubemap.h"
#include "Core/Texture.h"
#include "Core/Log.h"

namespace Nightbird::Editor
{
	static constexpr const char* s_FaceKeys[6] = { "pos_x", "neg_x", "pos_y", "neg_y", "pos_z", "neg_z" };
	static constexpr const char* s_FaceNames[6] = { "+X", "-X", "+Y", "-Y", "+Z", "-Z" };
	
	void CubemapCooker::Cook(const AssetInfo& assetInfo, const std::filesystem::path& outputDir, Core::AssetManager& assetManager, CookTarget target, Endianness endianness)
	{
		std::filesystem::create_directories(outputDir);
		std::filesystem::path outputPath = outputDir / (uuids::to_string(assetInfo.uuid) + ".nbcubemap");

		CookedCubemap cooked = GatherFaces(assetInfo, assetManager);

		if (cooked.data.empty())
		{
			Core::Log::Error("CubemapCooker: Failed to cook: " + outputPath.string());
			return;
		}
		
		BinaryWriter writer(outputPath, endianness);

		// Type signature
		writer.WriteUInt8('C');
		writer.WriteUInt8('U');
		writer.WriteUInt8('B');
		writer.WriteUInt8('E');

		// Version
		writer.WriteUInt32(1);

		// Texture format
		writer.WriteUInt32(static_cast<uint32_t>(cooked.format));

		// Face size
		writer.WriteUInt32(cooked.faceSize);

		// Total data size
		writer.WriteUInt32(static_cast<uint32_t>(cooked.data.size()));

		writer.WriteRawBytes(cooked.data.data(), cooked.data.size());

		Core::Log::Info("CubemapCooker: Cooked cubemap: " + outputPath.string());
	}

	CubemapCooker::CookedCubemap CubemapCooker::GatherFaces(const AssetInfo& assetInfo, Core::AssetManager& assetManager)
	{
		std::array<std::shared_ptr<Core::Texture>, 6> textures;
		for (int i = 0; i < 6; ++i)
		{
			auto it = assetInfo.tags.find(s_FaceKeys[i]);
			if (it == assetInfo.tags.end() || it->second.empty())
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " UUID is missing");
				return {};
			}

			auto faceUUID = uuids::uuid::from_string(it->second);
			if (!faceUUID)
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " UUID is invalid");
				return {};
			}

			auto texture = assetManager.Load<Core::Texture>(*faceUUID);
			if (!texture)
			{
				Core::Log::Error("CubemapCooker: Failed to load face: " + std::string(s_FaceNames[i]));
				return {};
			}

			textures[i] = texture;
		}

		const Core::TextureFormat format = textures[0]->GetFormat();

		if (Core::IsCompressed(format))
		{
			Core::Log::Error("CubemapCooker: Compressed texture formats are not supported");
			return {};
		}

		const uint32_t bytesPerPixel = Core::BytesPerPixel(format);
		const uint32_t faceSize = textures[0]->GetWidth();
		const size_t faceBytes = size_t(faceSize) * faceSize * bytesPerPixel;

		if (faceSize == 0)
		{
			Core::Log::Error("CubemapCooker: Face size is zero");
			return {};
		}

		for (int i = 0; i < 6; ++i)
		{
			const uint32_t width = textures[i]->GetWidth();
			const uint32_t height = textures[i]->GetHeight();

			if (width != height)
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " is " + std::to_string(width) + "x" + std::to_string(height) + ", expected " + std::to_string(faceSize) + "x" + std::to_string(faceSize));
				return {};
			}

			if (textures[i]->GetFormat() != format)
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " format differs from +X face in: " + assetInfo.path.string());
				return {};
			}

			if (textures[i]->GetData().size() != faceBytes)
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " has unexpected data size in: " + assetInfo.path.string());
				return {};
			}
		}

		CookedCubemap result;
		result.format = format;
		result.faceSize = faceSize;
		result.data.reserve(faceBytes * 6);

		for (int i = 0; i < 6; ++i)
		{
			const auto& faceData = textures[i]->GetData();
			result.data.insert(result.data.end(), faceData.begin(), faceData.end());
		}
		
		Rotate180(result.data, 2, faceSize, bytesPerPixel); // +Y
		Rotate180(result.data, 3, faceSize, bytesPerPixel); // -Y

		return result;
	}

	std::vector<uint8_t> CubemapCooker::CookRGBA8(const AssetInfo& assetInfo, Core::AssetManager& assetManager)
	{
		std::array<std::shared_ptr<Core::Texture>, 6> textures;
		for (int i = 0; i < 6; ++i)
		{
			auto it = assetInfo.tags.find(s_FaceKeys[i]);
			if (it == assetInfo.tags.end() || it->second.empty())
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " UUID is missing");
				return {};
			}

			auto faceUUID = uuids::uuid::from_string(it->second);
			if (!faceUUID)
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " UUID is invalid");
				return {};
			}
			
			auto texture = assetManager.Load<Core::Texture>(*faceUUID);
			if (!texture)
			{
				Core::Log::Error("CubemapCooker: Failed to load face: " + std::string(s_FaceNames[i]));
				return {};
			}

			textures[i] = texture;
		}

		for (int i = 0; i < 6; ++i)
		{
			if (textures[i]->GetWidth() != textures[i]->GetHeight())
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " is not square (" + std::to_string(textures[i]->GetWidth()) + "x" + std::to_string(textures[i]->GetHeight()) + ")");
				return {};
			}
		}

		uint32_t faceSize = textures[0]->GetWidth();
		for (int i = 1; i < 6; ++i)
		{
			if (textures[i]->GetWidth() != faceSize)
			{
				Core::Log::Error("CubemapCooker: Face " + std::string(s_FaceNames[i]) + " size (" + std::to_string(textures[i]->GetWidth()) + ") does not match +X face size (" + std::to_string(faceSize) + ")");
				return {};
			}
		}

		std::vector<uint8_t> result;
		result.reserve(faceSize * faceSize * 4 * 6);

		for (int i = 0; i < 6; ++i)
		{
			const auto& faceData = textures[i]->GetData();
			result.insert(result.end(), faceData.begin(), faceData.end());
		}

		return result;
	}
}
