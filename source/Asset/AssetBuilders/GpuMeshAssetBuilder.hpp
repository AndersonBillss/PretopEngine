#pragma once
#include "AssetBuilder.hpp"
#include "GpuMeshAssetData.hpp"
#include "../LoadGlb.hpp"
#include "../../Core/GraphicsContext.hpp"

namespace Pretop::Asset
{
    class GpuMeshAssetBuilder : public AssetBuilder
    {
    private:
        std::unique_ptr<GpuMeshAssetData> _assetData;
        ParsedData _parsedData;
        Core::GraphicsContext _context;

    public:
        explicit GpuMeshAssetBuilder(Core::GraphicsContext context);
        void ThreadLoadStep(const AssetBytes &bytes) override;
        std::unique_ptr<AssetData> FinalizeLoadStep() override;
        AssetType GetAssetType() override;
    };
}
