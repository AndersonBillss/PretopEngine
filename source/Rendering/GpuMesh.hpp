#pragma once
#include <webgpu/webgpu.h>

namespace Pretop::Rendering
{
    struct GpuMesh
    {
        WGPUBuffer VertexBuffer;
        WGPUBuffer IndexBuffer;
        WGPUIndexFormat IndexFormat;
    };
}
