#pragma once
#include "../AssetData.hpp"
#include "../../Rendering/GpuMesh.hpp"

namespace Pretop::Asset
{
    struct GpuMeshAssetData : AssetData
    {
        Rendering::GpuMesh data{};
        void *GetData() override;
        ~GpuMeshAssetData() override;
    };
}
