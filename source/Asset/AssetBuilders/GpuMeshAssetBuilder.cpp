#include "GpuMeshAssetBuilder.hpp"
#include <type_traits>
#include <variant>
#include <vector>

namespace Pretop::Asset
{
    GpuMeshAssetBuilder::GpuMeshAssetBuilder(Core::GraphicsContext context)
        : _context(context)
    {
    }

    void GpuMeshAssetBuilder::ThreadLoadStep(const AssetBytes &bytes)
    {
        this->_parsedData = LoadGlb(bytes);
    }

    std::unique_ptr<AssetData> GpuMeshAssetBuilder::FinalizeLoadStep()
    {
        this->_assetData = std::make_unique<GpuMeshAssetData>();

        WGPUBufferDescriptor vertexBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
        vertexBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Vertex;
        vertexBufferDesc.size = this->_parsedData.Vertices.size() * sizeof(Vertex);
        vertexBufferDesc.mappedAtCreation = false;
        this->_assetData->data.vertexBuffer =
            wgpuDeviceCreateBuffer(this->_context.Device, &vertexBufferDesc);
        wgpuQueueWriteBuffer(
            this->_context.Queue,
            this->_assetData->data.vertexBuffer,
            0,
            this->_parsedData.Vertices.data(),
            vertexBufferDesc.size);

        std::visit(
            [this](const auto &indices)
            {
                using Index = typename std::decay_t<decltype(indices)>::value_type;
                this->_assetData->data.indexFormat =
                    std::is_same<Index, uint16_t>::value
                        ? WGPUIndexFormat_Uint16
                        : WGPUIndexFormat_Uint32;

                WGPUBufferDescriptor indexBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
                indexBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Index;
                indexBufferDesc.size = indices.size() * sizeof(Index);
                indexBufferDesc.mappedAtCreation = false;
                this->_assetData->data.indexBuffer =
                    wgpuDeviceCreateBuffer(this->_context.Device, &indexBufferDesc);
                wgpuQueueWriteBuffer(
                    this->_context.Queue,
                    this->_assetData->data.indexBuffer,
                    0,
                    indices.data(),
                    indexBufferDesc.size);
            },
            this->_parsedData.Indices);

        return std::move(this->_assetData);
    }

    AssetType GpuMeshAssetBuilder::GetAssetType()
    {
        return AssetType::GpuMesh;
    }
}
