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
        Core::Handle AddPbrObject(Pretop::Asset::Reference<GpuMesh> object);
        void SetObject(Core::Handle objectHandle, Math::Vec3 position, Math::Euler rotation, float scale);
        void SetPbrTransform(Core::Handle objectHandle, Math::Vec3 position, Math::Euler rotation, float scale);
        void SetPbrMaterial(Core::Handle objectHandle, Math::Vec4 baseColor, float metallic, float roughness);
        void Render(WGPUTextureView windowView, Camera &cam);
        bool PollReady();

    private:
        void _initializePlainObjectRenderPipeline(WGPUShaderModule shaderModule);
        void _initializePbrRenderPipeline(WGPUShaderModule shaderModule);

        WGPUBindGroupLayout _createCameraBindGroupLayout();
        WGPUBindGroupLayout _createObjectBindGroupLayout();
        WGPUBindGroupLayout _createPbrBindGroupLayout();
        WGPUBindGroupLayout _createPbrMaterialBindGroupLayout();

        bool _pollPbrShaderReady();
        bool _pollPlainObjectShaderReady();

        struct CameraUniforms
        {
            Math::Mat4x4 ProjectionMatrix;
            Math::Mat4x4 ViewMatrix;
            Math::Vec3 Position;
            float _pad[1];
        };

        struct PbrObjectUniforms
        {
            Math::Mat4x4 ModelMatrix;
        };

        struct PbrMaterialUniforms
        {
            Math::Vec4 BaseColor;
            float Metallic;
            float Roughness;
            float Padding[2];
        };

        struct PbrUniformData
        {
            PbrObjectUniforms ObjectUniforms;
            PbrMaterialUniforms MaterialUniforms;
            WGPUBuffer ObjectBuffer;
            WGPUBuffer MaterialBuffer;
            WGPUBindGroup ObjectBindGroup;
            WGPUBindGroup MaterialBindGroup;
        };

        struct PbrState
        {
            PbrObjectUniforms ObjectUniforms;
            Asset::Reference<RHI::Shader> ShaderRef;
            WGPUBindGroupLayout ObjectBindGroupLayout;
            WGPUBindGroupLayout MaterialBindGroupLayout;
            WGPURenderPipeline Pipeline;
            bool ShaderLoaded = false;
        };

        PbrState _pbrState;

        struct PlainObjectUniforms
        {
            Math::Mat4x4 ModelMatrix;
            float Color;
            float Time;
            float Pad[2];
        };

        struct PlainObjectUniformData
        {
            PlainObjectUniforms UniformData;
            WGPUBuffer UniformBuffer;
            WGPUBindGroup BindGroup;
        };

        PlainObjectUniforms _createObjectUniforms(Math::Vec3 position, Math::Euler rotation, float scale);

        struct ObjectData
        {
            Asset::Reference<GpuMesh> Mesh;
            std::variant<PlainObjectUniformData, PbrUniformData> Uniforms;
            bool UniformsDirty = false;
        };

        struct PlainObjectState
        {
            PbrObjectUniforms ObjectUniforms;
            Asset::Reference<RHI::Shader> ShaderRef;
            WGPUBindGroupLayout ObjectBindGroupLayout;
            WGPURenderPipeline Pipeline;
            bool ShaderLoaded = false;
        };

        PlainObjectState _plainObjectState;

        const WGPUTextureFormat _depthTextureFormat = WGPUTextureFormat_Depth24Plus;
        CameraUniforms _cameraUniforms;
        WGPUBindGroup _cameraBindGroup;
        Core::GraphicsContext _ctx;
        WGPUTextureView _depthTextureView;
        WGPUTextureView _windowView;
        WGPUBuffer _cameraUniformBuffer;
        WGPUTextureFormat _windowFormat;
        WGPUBindGroupLayout _cameraBindGroupLayout;

        Core::RecordTable<ObjectData> _objects;
    };
}