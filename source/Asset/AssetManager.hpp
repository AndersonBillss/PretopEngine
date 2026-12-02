#pragma once

#include "LoadGlb.hpp"
#include "AssetLoader.hpp"
#include "AssetType.hpp"
#include "AssetBuilders/AssetBuilder.hpp"
#include "Reference.hpp"
#include "../Rendering/GpuMesh.hpp"
#include "../Core/JobSystem.hpp"
#include "../Core/GraphicsContext.hpp"
#include "../Core/PagedVector.hpp"
#include "../Asset/GPUTexture.hpp"
#include "../RHI/Shader.hpp"

#include <memory>
#include <string>
#include <string_view>

namespace Pretop::Asset
{
    class AssetManager
    {
    public:
        enum class AssetResult
        {
            Success,
            InvalidReference,
            WrongType,
            NotReady,
            Failed,
        };


        template <class T>
        Reference<T> castReference(UntypedReference assetReference)
        {
            return {assetReference.handle};
        }

        using AssetId = uint64_t;

    private:
        struct AssetReferenceRecord
        {
            AssetManager::AssetId AssetId;
        };

        struct AssetEntry
        {
            AssetType Type;
            std::string ErrorText;
            std::unique_ptr<AssetData> Data;
            AssetManager::AssetResult Result;
            uint32_t RefCount = 0;
        };

    public:
        AssetManager(
            std::unique_ptr<AssetLoader> assetLoader,
            Core::GraphicsContext graphicsContext);
        ~AssetManager();

        Reference<ParsedData> LoadModel(AssetId assetId);
        AssetResult GetGlbData(Reference<ParsedData> reference, ParsedData **data);

        Reference<RHI::Shader> LoadShaderModule(AssetId assetId);
        AssetResult GetShaderModule(Reference<RHI::Shader> reference, RHI::Shader **shader);

        Reference<WGPUTexture> LoadTexture(AssetId assetId);
        AssetResult GetTexture(Reference<WGPUTexture> reference, WGPUTexture **texture);

        Reference<Rendering::GpuMesh> LoadGpuMesh(AssetId assetId);
        AssetResult GetGpuMesh(Reference<WGPUTexture> reference, Rendering::GpuMesh **mesh);

        UntypedReference LoadAsset(AssetId assetId, std::unique_ptr<AssetBuilder> assetBuilder)
        {
            return _loadAsset(assetId, std::move(assetBuilder));
        };
        AssetResult GetAsset(UntypedReference reference, AssetType type, void **data);

        AssetResult GetResult(UntypedReference reference);
        std::string GetError(UntypedReference reference);
        void Release(UntypedReference reference);

        template <class T>
        Reference<T> CopyReference(Reference<T> reference)
        {
            return {CopyReference(reinterpret_cast<UntypedReference>(reference)).handle};
        };
        UntypedReference CopyReference(UntypedReference reference);

    private:
        UntypedReference _loadAsset(AssetId assetId, std::unique_ptr<AssetBuilder> assetBuilder);
        AssetResult _getAsset(UntypedReference reference, AssetType type, AssetEntry **entry);

        UntypedReference _addReferenceRecord(AssetId assetId);

        std::unique_ptr<AssetLoader> _assetLoader;
        Core::GraphicsContext _graphicsContext;
        Core::RecordTable<AssetReferenceRecord> _records;
        std::unordered_map<AssetId, AssetEntry> _assets;
    };
} // namespace Pretop::Asset
