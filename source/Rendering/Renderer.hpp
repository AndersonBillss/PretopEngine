#pragma once
#include "../Core/RecordTable.hpp"
#include "../Asset/AssetManager.hpp"
#include "../Core/GraphicsContext.hpp"
#include "../Math/Linalg/Mat4x4.hpp"
#include "GpuMesh.hpp"
#include "Camera.hpp"

namespace Pretop::Rendering
{
    class Renderer
    {
    public:
        Renderer(Pretop::Asset::AssetManager *assetManager, Core::GraphicsContext ctx, WGPUTextureFormat windowFormat);
        Core::Handle AddObject(Pretop::Asset::Reference<GpuMesh> object);
        void SetObject(Core::Handle objectHandle, Math::Vec3 position, Math::Euler rotation, float scale);
        void Render(WGPUTextureView windowView, Camera &cam);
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

        ObjectUniforms _createObjectUniforms(Math::Vec3 position, Math::Euler rotation, float scale);

        struct ObjectData
        {
            Asset::Reference<GpuMesh> Mesh;
            WGPUBuffer UniformBuffer;
            ObjectUniforms Uniforms;
            bool UniformsDirty = false;
            WGPUBindGroup BindGroup;
        };

        CameraUniforms _cameraUniforms;
        ObjectUniforms _objectUniforms;
        Core::GraphicsContext _ctx;
        Asset::Reference<RHI::Shader> _shaderRef;
        WGPUTextureView _windowView;
        WGPURenderPassDepthStencilAttachment _depthStencilAttachment;
        WGPUBindGroup _cameraBindGroup;
        WGPUBindGroupLayout _objectBindGroupLayout;
        WGPUBuffer _cameraUniformBuffer;
        WGPURenderPipeline _pipeline;
        WGPUTextureFormat _windowFormat;
        Core::RecordTable<ObjectData> _objects;
        bool _shaderLoaded;
    };
}