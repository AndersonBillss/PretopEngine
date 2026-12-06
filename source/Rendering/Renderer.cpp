#include <array>
#include <cstring>
#include "Renderer.hpp"
#include "../SHARED_/GetAssetId.hpp"

namespace Pretop::Rendering
{
    WGPUStringView wgpuStr(const char *data)
    {
        size_t len = strlen(data);
        return {
            /*.data=*/data,
            /*.length=*/len,
        };
    }

    Renderer::Renderer(Pretop::Asset::AssetManager *assetManager, Core::GraphicsContext ctx, WGPUTextureFormat windowFormat)
    {
        this->_ctx = ctx;
        this->_windowFormat = windowFormat;
        this->_shaderRef = assetManager->LoadShaderModule(Pretop::Utils::GetAssetId("shaders/shader.wgsl"));
        this->_shaderLoaded = false;
    }

    void Renderer::AddObject(Pretop::Asset::Reference<GpuMesh> object)
    {
        this->_objects.push_back(object);
    }

    void Renderer::Render(WGPUTextureView windowView, Camera &cam)
    {
        this->_cameraUniforms.ViewMatrix = cam.GetViewMatrix();
        this->_cameraUniforms.ProjectionMatrix = cam.GetProjectionMatrix();
        wgpuQueueWriteBuffer(
            this->_ctx.Queue,
            this->_cameraUniformBuffer,
            0,
            &this->_cameraUniforms,
            sizeof(CameraUniforms));

        wgpuQueueWriteBuffer(
            this->_ctx.Queue,
            this->_objectUniformBuffer,
            0,
            &this->_objectUniforms,
            sizeof(ObjectUniforms));

        WGPUCommandEncoderDescriptor encoderDescriptor = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Command encoder"),
        };
        WGPUCommandEncoder encoder = wgpuDeviceCreateCommandEncoder(this->_ctx.Device, &encoderDescriptor);

        WGPURenderPassColorAttachment renderPassColorAttachment = {
            /*.nextInChain=*/nullptr,
            /*.view=*/windowView,
            /*.depthSlice=*/WGPU_DEPTH_SLICE_UNDEFINED,
            /*.resolveTarget=*/nullptr,
            /*.loadOp=*/WGPULoadOp_Clear,
            /*.storeOp=*/WGPUStoreOp_Store,
            /*.clearValue=*/WGPUColor{0.2, 0.2, 0.2, 1.0},
        };
        WGPURenderPassDescriptor renderPassDescriptor = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Texture render pass"),
            /*.colorAttachmentCount=*/1,
            /*.colorAttachments=*/&renderPassColorAttachment,
            /*.depthStencilAttachment=*/&this->_depthStencilAttachment,
            /*.occlusionQuerySet=*/nullptr,
            /*.timestampWrites=*/nullptr,
        };
        WGPURenderPassEncoder renderPass = wgpuCommandEncoderBeginRenderPass(encoder, &renderPassDescriptor);

        GpuMesh *objectMesh = nullptr;
        if (this->_objects[0].GetData(&objectMesh) == Pretop::Asset::AssetResult::Success)
        {
            wgpuRenderPassEncoderSetPipeline(renderPass, this->_pipeline);
            wgpuRenderPassEncoderSetVertexBuffer(
                renderPass, 0, objectMesh->VertexBuffer, 0, wgpuBufferGetSize(objectMesh->VertexBuffer));
            wgpuRenderPassEncoderSetIndexBuffer(
                renderPass, objectMesh->IndexBuffer, objectMesh->IndexFormat, 0, wgpuBufferGetSize(objectMesh->IndexBuffer));
            wgpuRenderPassEncoderSetBindGroup(renderPass, 0, this->_cameraBindGroup, 0, nullptr);
            wgpuRenderPassEncoderSetBindGroup(renderPass, 1, this->_objectBindGroup, 0, nullptr);

            int indexSize = objectMesh->IndexFormat == WGPUIndexFormat_Uint16 ? sizeof(uint16_t) : sizeof(uint32_t);
            wgpuRenderPassEncoderDrawIndexed(
                renderPass, wgpuBufferGetSize(objectMesh->IndexBuffer) / indexSize, 1, 0, 0, 0);
        }

        wgpuRenderPassEncoderEnd(renderPass);
        wgpuRenderPassEncoderRelease(renderPass);

        WGPUCommandBufferDescriptor cmdBufferDescriptor = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Plain model command buffer"),
        };
        WGPUCommandBuffer commandBuffer = wgpuCommandEncoderFinish(encoder, &cmdBufferDescriptor);

        wgpuQueueSubmit(this->_ctx.Queue, 1, &commandBuffer);

        wgpuCommandEncoderRelease(encoder);
    }

    void Renderer::UpdateModelMatrix(Math::Mat4x4 Model)
    {
        this->_objectUniforms.ModelMatrix = Model;
    }

    bool Renderer::PollReady()
    {
        if (this->_shaderLoaded == true)
        {
            return true;
        }
        Pretop::RHI::Shader *shader;
        auto result = this->_shaderRef.GetData(&shader);
        if (result != Asset::AssetResult::Success)
        {
            if (result != Asset::AssetResult::NotReady)
            {
                std::cout << this->_shaderRef.GetError() << std::endl;
            }
            return false;
        }
        this->_afterShadersLoadedStep(shader->WgpuShader);
        this->_shaderLoaded = true;
        return true;
    }

    void Renderer::_afterShadersLoadedStep(WGPUShaderModule shaderModule)
    {
        WGPUVertexAttribute vertexAttributes[2];
        vertexAttributes[0] = {
            /*.nextInChain=*/nullptr,
            /*.format=*/WGPUVertexFormat_Float32x3,
            /*.offset=*/0,
            /*.shaderLocation=*/0,
        };
        vertexAttributes[1] = {
            /*.nextInChain=*/nullptr,
            /*.format=*/WGPUVertexFormat_Float32x3,
            /*.offset=*/sizeof(float) * 3,
            /*.shaderLocation=*/1,
        };
        WGPUVertexBufferLayout vertexBufferLayout = {
            /*.nextInChain=*/nullptr,
            /*.stepMode=*/WGPUVertexStepMode_Vertex,
            /*.arrayStride=*/sizeof(float) * 6,
            /*.attributeCount=*/2,
            /*.attributes=*/vertexAttributes,
        };

        WGPUBindGroupLayout cameraBindGroupLayout = this->_createCameraBindGroupLayout();
        WGPUBindGroupLayout objectBindGroupLayout = this->_createObjectBindGroupLayout();
        WGPUBindGroupLayout bindGroupLayouts[2] = {cameraBindGroupLayout, objectBindGroupLayout};

        WGPUBufferDescriptor cameraBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
        cameraBufferDesc.label = wgpuStr("Camera Uniform Buffer");
        cameraBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform;
        cameraBufferDesc.size = sizeof(CameraUniforms);
        cameraBufferDesc.mappedAtCreation = false;
        this->_cameraUniformBuffer = wgpuDeviceCreateBuffer(this->_ctx.Device, &cameraBufferDesc);

        WGPUBufferDescriptor objectBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
        objectBufferDesc.label = wgpuStr("Object Uniform Buffer");
        objectBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform;
        objectBufferDesc.size = sizeof(ObjectUniforms);
        objectBufferDesc.mappedAtCreation = false;
        this->_objectUniformBuffer = wgpuDeviceCreateBuffer(this->_ctx.Device, &objectBufferDesc);

        WGPUBindGroupLayoutEntry bindingLayoutEntries[2] = {WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT};
        bindingLayoutEntries[0].binding = 0;
        bindingLayoutEntries[0].buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntries[0].buffer.minBindingSize = sizeof(CameraUniforms);
        bindingLayoutEntries[0].buffer.hasDynamicOffset = false;
        bindingLayoutEntries[0].visibility = WGPUShaderStage_Vertex;

        bindingLayoutEntries[1].binding = 1;
        bindingLayoutEntries[1].buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntries[1].buffer.minBindingSize = sizeof(ObjectUniforms);
        bindingLayoutEntries[1].buffer.hasDynamicOffset = false;
        bindingLayoutEntries[1].visibility = WGPUShaderStage_Vertex;

        WGPUBindGroupLayoutDescriptor bindGroupLayoutDesc{};
        bindGroupLayoutDesc.nextInChain = nullptr;
        bindGroupLayoutDesc.entryCount = 2;
        bindGroupLayoutDesc.entries = bindingLayoutEntries;

        WGPUBindGroupLayout bindGroupLayout = wgpuDeviceCreateBindGroupLayout(this->_ctx.Device, &bindGroupLayoutDesc);

        WGPUPipelineLayoutDescriptor pipelineLayoutDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Pipeline layout"),
            /*.bindGroupLayoutCount=*/2,
            /*.bindGroupLayouts=*/bindGroupLayouts,
            /*.immediateSize=*/0};

        WGPUPipelineLayout pipelineLayout = wgpuDeviceCreatePipelineLayout(this->_ctx.Device, &pipelineLayoutDesc);

        WGPUBindGroupEntry bindings[2] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
        bindings[0].binding = 0;
        bindings[0].buffer = this->_cameraUniformBuffer;
        bindings[0].size = sizeof(CameraUniforms);

        bindings[1].binding = 1;
        bindings[1].buffer = this->_cameraUniformBuffer;
        bindings[1].size = sizeof(CameraUniforms);

        WGPUBindGroupEntry cameraBindings = WGPU_BIND_GROUP_ENTRY_INIT;
        cameraBindings.binding = 0;
        cameraBindings.buffer = this->_cameraUniformBuffer;
        cameraBindings.size = sizeof(CameraUniforms);

        WGPUBindGroupDescriptor cameraBindGroupDesc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        cameraBindGroupDesc.nextInChain = nullptr;
        cameraBindGroupDesc.label = wgpuStr("Camera Bind Group");
        cameraBindGroupDesc.layout = cameraBindGroupLayout;
        cameraBindGroupDesc.entryCount = 1;
        cameraBindGroupDesc.entries = &cameraBindings;
        this->_cameraBindGroup = wgpuDeviceCreateBindGroup(_ctx.Device, &cameraBindGroupDesc);

        WGPUBindGroupEntry objectBindings = WGPU_BIND_GROUP_ENTRY_INIT;
        objectBindings.binding = 0;
        objectBindings.buffer = this->_objectUniformBuffer;
        objectBindings.size = sizeof(ObjectUniforms);

        WGPUBindGroupDescriptor objectbindGroupDesc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        objectbindGroupDesc.nextInChain = nullptr;
        objectbindGroupDesc.label = wgpuStr("Object Bind Group");
        objectbindGroupDesc.layout = objectBindGroupLayout;
        objectbindGroupDesc.entryCount = 1;
        objectbindGroupDesc.entries = &objectBindings;
        this->_objectBindGroup = wgpuDeviceCreateBindGroup(_ctx.Device, &objectbindGroupDesc);

        _cameraUniforms.ProjectionMatrix = Math::Mat4x4::Identity();
        _cameraUniforms.ViewMatrix = Math::Mat4x4::Identity();
        wgpuQueueWriteBuffer(
            this->_ctx.Queue,
            this->_cameraUniformBuffer,
            0,
            &this->_cameraUniforms,
            sizeof(CameraUniforms));

        _objectUniforms.ModelMatrix = Math::Mat4x4::Identity();
        _objectUniforms.Color = 0;
        _objectUniforms.Time = 0;
        wgpuQueueWriteBuffer(
            this->_ctx.Queue,
            this->_objectUniformBuffer,
            0,
            &this->_objectUniforms,
            sizeof(ObjectUniforms));

        WGPUTextureFormat depthTextureFormat = WGPUTextureFormat_Depth24Plus;
        WGPUDepthStencilState depthStencilState = {
            /*.nextInChain=*/nullptr,
            /*.format=*/depthTextureFormat,
            /*.depthWriteEnabled=*/WGPUOptionalBool_True,
            /*.depthCompare=*/WGPUCompareFunction_Less,
            /*.stencilFront=*/WGPU_STENCIL_FACE_STATE_INIT,
            /*.stencilBack=*/WGPU_STENCIL_FACE_STATE_INIT,
            /*.stencilReadMask=*/0xFFFFFFFF,
            /*.stencilWriteMask=*/0xFFFFFFFF,
            /*.depthBias=*/0,
            /*.depthBiasSlopeScale=*/0.f,
            /*.depthBiasClamp=*/0.f,
        };

        WGPUTextureDescriptor depthTextureDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Depth texture"),
            /*.usage=*/WGPUTextureUsage_RenderAttachment,
            /*.dimension=*/WGPUTextureDimension_2D,
            /*.size=*/{800, 600, 1},
            /*.format=*/depthTextureFormat,
            /*.mipLevelCount=*/1,
            /*.sampleCount=*/1,
            /*.viewFormatCount=*/1,
            /*.viewFormats=*/&depthTextureFormat,
        };
        WGPUTexture depthTexture = wgpuDeviceCreateTexture(this->_ctx.Device, &depthTextureDesc);

        WGPUTextureViewDescriptor depthTextureViewDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Depth texture view"),
            /*.format=*/depthTextureFormat,
            /*.dimension=*/WGPUTextureViewDimension_2D,
            /*.baseMipLevel=*/0,
            /*.mipLevelCount=*/1,
            /*.baseArrayLayer=*/0,
            /*.arrayLayerCount=*/1,
            /*.aspect=*/WGPUTextureAspect_DepthOnly,
            /*.usage=*/WGPUTextureUsage_RenderAttachment,
        };
        WGPUTextureView depthTextureView = wgpuTextureCreateView(depthTexture, &depthTextureViewDesc);

        this->_depthStencilAttachment = {
            /*.nextInChain=*/nullptr,
            /*.view=*/depthTextureView,
            /*.depthLoadOp=*/WGPULoadOp_Clear,
            /*.depthStoreOp=*/WGPUStoreOp_Store,
            /*.depthClearValue=*/1.0f,
            /*.depthReadOnly=*/false,
            /*.stencilLoadOp=*/WGPULoadOp_Undefined,
            /*.stencilStoreOp=*/WGPUStoreOp_Undefined,
            /*.stencilClearValue=*/0,
            /*.stencilReadOnly=*/false,
        };

        WGPUColorTargetState colorTargetState = {
            /*.nextInChain=*/nullptr,
            /*.format=*/this->_windowFormat,
            /*.blend=*/nullptr,
            /*.writeMask=*/WGPUColorWriteMask_All,
        };
        WGPUFragmentState fragmentState = {
            /*.nextInChain=*/nullptr,
            /*.module=*/shaderModule,
            /*.entryPoint=*/wgpuStr("fs_main"),
            /*.constantCount=*/0,
            /*.constants=*/nullptr,
            /*.targetCount=*/1,
            /*.targets=*/&colorTargetState,
        };

        WGPURenderPipelineDescriptor pipelineDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/WGPU_STRING_VIEW_INIT,
            /*.layout=*/pipelineLayout,
            /*.vertex=*/{
                /*.nextInChain=*/nullptr,
                /*.module=*/shaderModule,
                /*.entryPoint=*/wgpuStr("vs_main"),
                /*.constantCount=*/0,
                /*.constants=*/nullptr,
                /*.bufferCount=*/1,
                /*.buffers=*/&vertexBufferLayout,
            },
            /*.primitive=*/{
                /*.nextInChain=*/nullptr,
                /*.topology=*/WGPUPrimitiveTopology_TriangleList,
                /*.stripIndexFormat=*/WGPUIndexFormat_Undefined,
                /*.frontFace=*/WGPUFrontFace_CCW,
                /*.cullMode=*/WGPUCullMode_Back,
                /*.unclippedDepth=*/false,
            },
            /*.depthStencil=*/&depthStencilState,
            /*.multisample=*/{
                /*.nextInChain=*/nullptr,
                /*.count=*/1,
                /*.mask=*/0xFFFFFFFF,
                /*.alphaToCoverageEnabled=*/false,
            },
            /*.fragment=*/&fragmentState,
        };
        this->_pipeline = wgpuDeviceCreateRenderPipeline(this->_ctx.Device, &pipelineDesc);
    }

    WGPUBindGroupLayout Renderer::_createCameraBindGroupLayout()
    {
        WGPUBindGroupLayoutEntry bindingLayoutEntry = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        bindingLayoutEntry.binding = 0;
        bindingLayoutEntry.buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntry.buffer.minBindingSize = sizeof(CameraUniforms);
        bindingLayoutEntry.buffer.hasDynamicOffset = false;
        bindingLayoutEntry.visibility = WGPUShaderStage_Vertex;

        WGPUBindGroupLayoutDescriptor bindGroupLayoutDesc{};
        bindGroupLayoutDesc.nextInChain = nullptr;
        bindGroupLayoutDesc.label = wgpuStr("Camera Bind Group Layout");
        bindGroupLayoutDesc.entryCount = 1;
        bindGroupLayoutDesc.entries = &bindingLayoutEntry;

        return wgpuDeviceCreateBindGroupLayout(this->_ctx.Device, &bindGroupLayoutDesc);
    }

    WGPUBindGroupLayout Renderer::_createObjectBindGroupLayout()
    {
        WGPUBindGroupLayoutEntry bindingLayoutEntry = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        bindingLayoutEntry.binding = 0;
        bindingLayoutEntry.buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntry.buffer.minBindingSize = sizeof(ObjectUniforms);
        bindingLayoutEntry.buffer.hasDynamicOffset = false;
        bindingLayoutEntry.visibility = WGPUShaderStage_Vertex;

        WGPUBindGroupLayoutDescriptor bindGroupLayoutDesc{};
        bindGroupLayoutDesc.nextInChain = nullptr;
        bindGroupLayoutDesc.label = wgpuStr("Object Bind Group Layout");
        bindGroupLayoutDesc.entryCount = 1;
        bindGroupLayoutDesc.entries = &bindingLayoutEntry;

        return wgpuDeviceCreateBindGroupLayout(this->_ctx.Device, &bindGroupLayoutDesc);
    }
}
