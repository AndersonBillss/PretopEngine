#pragma once
#include <webgpu/webgpu.h>

namespace Pretop::Rendering
{
    struct GpuMesh
    {
        WGPUBuffer vertexBuffer;
        WGPUBuffer indexBuffer;
        WGPUIndexFormat indexFormat;
    };
}
