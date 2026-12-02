#include "GpuMeshAssetData.hpp"

namespace Pretop::Asset
{
    void *GpuMeshAssetData::GetData()
    {
        return &this->data;
    }

    GpuMeshAssetData::~GpuMeshAssetData()
    {
        if (this->data.vertexBuffer != nullptr)
        {
            wgpuBufferRelease(this->data.vertexBuffer);
        }
        if (this->data.indexBuffer != nullptr)
        {
            wgpuBufferRelease(this->data.indexBuffer);
        }
    }
}
