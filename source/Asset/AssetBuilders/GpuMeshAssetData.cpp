#include "GpuMeshAssetData.hpp"

namespace Pretop::Asset
{
    void *GpuMeshAssetData::GetData()
    {
        return &this->data;
    }

    GpuMeshAssetData::~GpuMeshAssetData()
    {
        if (this->data.VertexBuffer != nullptr)
        {
            wgpuBufferRelease(this->data.VertexBuffer);
        }
        if (this->data.IndexBuffer != nullptr)
        {
            wgpuBufferRelease(this->data.IndexBuffer);
        }
    }
}
