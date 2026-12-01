#pragma once
#include "../Core/RecordTable.hpp"
#include "../Asset/AssetManager.hpp"
#include "../Core/GraphicsContext.hpp"
#include "../Math/Linalg/Mat4x4.hpp"
#include "Camera.hpp"

namespace Pretop::Rendering
{
    class Renderer
    {
    public:
        struct GpuMesh
        {
            WGPUBuffer vertexBuffer;
            WGPUBuffer indexBuffer;
            WGPUIndexFormat indexFormat;
        };

        Renderer(Pretop::Asset::AssetManager *assetManager, Core::GraphicsContext ctx, WGPUTextureFormat windowFormat);
        void AddObject(GpuMesh object);
        void Render(WGPUTextureView windowView, Camera &cam);
        void UpdateModelMatrix(Math::Mat4x4 Model);
        bool PollReady();

    private:
        void _afterShadersLoadedStep(WGPUShaderModule shaderModule);

        WGPUBindGroupLayout _createCameraBindGroupLayout();
        WGPUBindGroupLayout _createObjectBindGroupLayout();

        struct CameraUniforms
        {
            Math::Mat4x4 ProjectionMatrix;
            Math::Mat4x4 ViewMatrix;
        };

        struct ObjectUniforms
        {
            Math::Mat4x4 ModelMatrix;
            float Color;
            float Time;
            float Pad[2];
        };

        CameraUniforms _cameraUniforms;
        ObjectUniforms _objectUniforms;
        Core::GraphicsContext _ctx;
        Asset::AssetManager *_assetManager;
        Asset::AssetManager::AssetReference<RHI::Shader> _shaderRef;
        WGPUTextureView _windowView;
        WGPURenderPassDepthStencilAttachment _depthStencilAttachment;
        WGPUBindGroup _cameraBindGroup;
        WGPUBindGroup _objectBindGroup;
        WGPUBuffer _uniformBuffer;
        WGPUBuffer _cameraUniformBuffer;
        WGPUBuffer _objectUniformBuffer;
        WGPURenderPipeline _pipeline;
        WGPUTextureFormat _windowFormat;
        std::vector<GpuMesh> _objects;
        bool _shaderLoaded;
    };
}