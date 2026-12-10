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
        void _initializePlainObjectRenderPipeline(WGPUShaderModule shaderModule);
        void _initializePlainObjectUniforms(WGPUShaderModule shaderModule);

        WGPUBindGroupLayout _createCameraBindGroupLayout();
        WGPUBindGroupLayout _createObjectBindGroupLayout();

        struct CameraUniforms
        {
            Math::Mat4x4 ProjectionMatrix;
            Math::Mat4x4 ViewMatrix;
        };

        struct PlainObjectUniforms
        {
            Math::Mat4x4 ModelMatrix;
            float Color;
            float Time;
            float Pad[2];
        };

        PlainObjectUniforms _createObjectUniforms(Math::Vec3 position, Math::Euler rotation, float scale);

        struct ObjectData
        {
            Asset::Reference<GpuMesh> Mesh;
            WGPUBuffer UniformBuffer;
            PlainObjectUniforms Uniforms;
            bool UniformsDirty = false;
            WGPUBindGroup BindGroup;
        };

        struct PlainObjectState
        {
            PlainObjectUniforms ObjectUniforms;
            Asset::Reference<RHI::Shader> ShaderRef;
            WGPUBindGroupLayout ObjectBindGroupLayout;
            WGPURenderPipeline Pipeline;
        };

        PlainObjectState _plainObjectState;

        static const WGPUTextureFormat _depthTextureFormat = WGPUTextureFormat_Depth24Plus;
        CameraUniforms _cameraUniforms;
        WGPUBindGroup _cameraBindGroup;
        Core::GraphicsContext _ctx;
        WGPUTextureView _depthTextureView;
        WGPUTextureView _windowView;
        WGPUBuffer _cameraUniformBuffer;
        WGPUTextureFormat _windowFormat;
        WGPUBindGroupLayout _cameraBindGroupLayout;

        Core::RecordTable<ObjectData> _objects;
        bool _shadersLoaded;
    };
}