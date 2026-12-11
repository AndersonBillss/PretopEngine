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
        this->_plainObjectState.ShaderRef = assetManager->LoadShaderModule(Pretop::Utils::GetAssetId("shaders/shader.wgsl"));
        this->_pbrState.ShaderRef = assetManager->LoadShaderModule(Pretop::Utils::GetAssetId("shaders/pbr.wgsl"));

        WGPUTextureDescriptor depthTextureDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Depth texture"),
            /*.usage=*/WGPUTextureUsage_RenderAttachment,
            /*.dimension=*/WGPUTextureDimension_2D,
            /*.size=*/{800, 600, 1},
            /*.format=*/this->_depthTextureFormat,
            /*.mipLevelCount=*/1,
            /*.sampleCount=*/1,
            /*.viewFormatCount=*/1,
            /*.viewFormats=*/&this->_depthTextureFormat,
        };
        WGPUTexture depthTexture = wgpuDeviceCreateTexture(this->_ctx.Device, &depthTextureDesc);

        WGPUTextureViewDescriptor depthTextureViewDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Depth texture view"),
            /*.format=*/this->_depthTextureFormat,
            /*.dimension=*/WGPUTextureViewDimension_2D,
            /*.baseMipLevel=*/0,
            /*.mipLevelCount=*/1,
            /*.baseArrayLayer=*/0,
            /*.arrayLayerCount=*/1,
            /*.aspect=*/WGPUTextureAspect_DepthOnly,
            /*.usage=*/WGPUTextureUsage_RenderAttachment,
        };
        this->_depthTextureView = wgpuTextureCreateView(depthTexture, &depthTextureViewDesc);

        this->_cameraBindGroupLayout = this->_createCameraBindGroupLayout();

        WGPUBufferDescriptor cameraBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
        cameraBufferDesc.label = wgpuStr("Camera Uniform Buffer");
        cameraBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform;
        cameraBufferDesc.size = sizeof(CameraUniforms);
        cameraBufferDesc.mappedAtCreation = false;
        this->_cameraUniformBuffer = wgpuDeviceCreateBuffer(this->_ctx.Device, &cameraBufferDesc);

        WGPUBindGroupEntry cameraBindings = WGPU_BIND_GROUP_ENTRY_INIT;
        cameraBindings.binding = 0;
        cameraBindings.buffer = this->_cameraUniformBuffer;
        cameraBindings.size = sizeof(CameraUniforms);

        WGPUBindGroupDescriptor cameraBindGroupDesc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        cameraBindGroupDesc.nextInChain = nullptr;
        cameraBindGroupDesc.label = wgpuStr("Camera Bind Group");
        cameraBindGroupDesc.layout = this->_cameraBindGroupLayout;
        cameraBindGroupDesc.entryCount = 1;
        cameraBindGroupDesc.entries = &cameraBindings;
        this->_cameraBindGroup = wgpuDeviceCreateBindGroup(_ctx.Device, &cameraBindGroupDesc);

        this->_cameraUniforms.ProjectionMatrix = Math::Mat4x4::Identity();
        this->_cameraUniforms.ViewMatrix = Math::Mat4x4::Identity();
        wgpuQueueWriteBuffer(
            this->_ctx.Queue,
            this->_cameraUniformBuffer,
            0,
            &this->_cameraUniforms,
            sizeof(CameraUniforms));

        this->_plainObjectState.ObjectBindGroupLayout = this->_createObjectBindGroupLayout();
        this->_pbrState.ObjectBindGroupLayout = this->_createPbrBindGroupLayout();
        this->_pbrState.MaterialBindGroupLayout = this->_createPbrMaterialBindGroupLayout();
    }

    Core::Handle Renderer::AddObject(Pretop::Asset::Reference<GpuMesh> object)
    {
        WGPUBufferDescriptor objectBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
        objectBufferDesc.label = wgpuStr("Object Uniform Buffer");
        objectBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform;
        objectBufferDesc.size = sizeof(PlainObjectUniforms);
        objectBufferDesc.mappedAtCreation = false;
        WGPUBuffer uniforms = wgpuDeviceCreateBuffer(this->_ctx.Device, &objectBufferDesc);

        PlainObjectUniforms initialUniforms = _createObjectUniforms(Math::Vec3{0, 0, 0}, Math::Euler{0, 0, 0}, 1);

        WGPUBindGroupEntry objectBindings = WGPU_BIND_GROUP_ENTRY_INIT;
        objectBindings.binding = 0;
        objectBindings.buffer = uniforms;
        objectBindings.size = sizeof(PlainObjectUniforms);

        WGPUBindGroupDescriptor objectbindGroupDesc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        objectbindGroupDesc.nextInChain = nullptr;
        objectbindGroupDesc.label = wgpuStr("Object Bind Group");
        objectbindGroupDesc.layout = this->_plainObjectState.ObjectBindGroupLayout;
        objectbindGroupDesc.entryCount = 1;
        objectbindGroupDesc.entries = &objectBindings;
        WGPUBindGroup objectBindGroup = wgpuDeviceCreateBindGroup(_ctx.Device, &objectbindGroupDesc);

        PlainObjectUniformData plainObjectUniforms = {
            /* UniformData= */ initialUniforms,
            /* UniformBuffer= */ uniforms,
            /* BindGroup= */ objectBindGroup,
        };

        ObjectData data = {
            /* .Mesh= */ object,
            /* .Uniforms= */ plainObjectUniforms,
            /* .UniformsDirty= */ true,
        };
        return this->_objects.Add(data);
    }

    Core::Handle Renderer::AddPbrObject(Pretop::Asset::Reference<GpuMesh> object)
    {
        WGPUBufferDescriptor objectBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
        objectBufferDesc.label = wgpuStr("PBR object uniform buffer");
        objectBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform;
        objectBufferDesc.size = sizeof(PbrObjectUniforms);
        objectBufferDesc.mappedAtCreation = false;
        WGPUBuffer objectUniforms = wgpuDeviceCreateBuffer(this->_ctx.Device, &objectBufferDesc);

        PbrObjectUniforms initialObjectUniforms;
        initialObjectUniforms.ModelMatrix = Math::Mat4x4::Identity();

        WGPUBindGroupEntry objectBindings = WGPU_BIND_GROUP_ENTRY_INIT;
        objectBindings.binding = 0;
        objectBindings.buffer = objectUniforms;
        objectBindings.size = sizeof(PbrObjectUniforms);

        WGPUBindGroupDescriptor objectbindGroupDesc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        objectbindGroupDesc.nextInChain = nullptr;
        objectbindGroupDesc.label = wgpuStr("PBR object bind group");
        objectbindGroupDesc.layout = this->_pbrState.ObjectBindGroupLayout;
        objectbindGroupDesc.entryCount = 1;
        objectbindGroupDesc.entries = &objectBindings;
        WGPUBindGroup objectBindGroup = wgpuDeviceCreateBindGroup(_ctx.Device, &objectbindGroupDesc);

        WGPUBufferDescriptor materialBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
        materialBufferDesc.label = wgpuStr("Pbr material uniform buffer");
        materialBufferDesc.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform;
        materialBufferDesc.size = sizeof(PbrMaterialUniforms);
        materialBufferDesc.mappedAtCreation = false;
        WGPUBuffer materialUniforms = wgpuDeviceCreateBuffer(this->_ctx.Device, &materialBufferDesc);

        PbrMaterialUniforms initialMaterialUniforms = PbrMaterialUniforms{
            /* .BaseColor= */ Math::Vec4{1, 1, 1, 1},
            /* .Metallic= */ 0.0f,
            /* .Roughness= */ 0.0f,
        };

        WGPUBindGroupEntry materialBindings = WGPU_BIND_GROUP_ENTRY_INIT;
        materialBindings.binding = 0;
        materialBindings.buffer = materialUniforms;
        materialBindings.size = sizeof(PbrMaterialUniforms);

        WGPUBindGroupDescriptor materialbindGroupDesc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        materialbindGroupDesc.nextInChain = nullptr;
        materialbindGroupDesc.label = wgpuStr("PBR material bind group");
        materialbindGroupDesc.layout = this->_pbrState.MaterialBindGroupLayout;
        materialbindGroupDesc.entryCount = 1;
        materialbindGroupDesc.entries = &materialBindings;
        WGPUBindGroup materialBindGroup = wgpuDeviceCreateBindGroup(_ctx.Device, &materialbindGroupDesc);

        PbrUniformData uniformData = {
            /* ObjectUniforms= */ initialObjectUniforms,
            /* MaterialUniforms= */ initialMaterialUniforms,
            /* ObjectBuffer= */ objectUniforms,
            /* MaterialBuffer= */ materialUniforms,
            /* ObjectBindGroup= */ objectBindGroup,
            /* MaterialBindGroup= */ materialBindGroup,
        };

        ObjectData data = {
            /* .Mesh= */ object,
            /* .Uniforms= */ uniformData,
            /* .UniformsDirty= */ true,
        };
        return this->_objects.Add(data);
    }

    void Renderer::SetObject(Core::Handle objectHandle, Math::Vec3 position, Math::Euler rotation, float scale)
    {
        auto *data = this->_objects[objectHandle];
        std::get<PlainObjectUniformData>(data->Uniforms).UniformData = _createObjectUniforms(position, rotation, scale);
        data->UniformsDirty = true;
    }

    void Renderer::SetPbrTransform(Core::Handle objectHandle, Math::Vec3 position, Math::Euler rotation, float scale)
    {
        auto *data = this->_objects[objectHandle];
        Math::Mat4x4 transformMat = Math::Mat4x4::Transform(position.X, position.Y, position.Z);
        Math::Mat4x4 rotateMat = rotation.ToMatrix();
        Math::Mat4x4 scaleMat = Math::Mat4x4::Scale(scale);
        std::get<PbrUniformData>(data->Uniforms).ObjectUniforms.ModelMatrix = transformMat * rotateMat * scaleMat;

        data->UniformsDirty = true;
    }

    void Renderer::SetPbrMaterial(Core::Handle objectHandle, Math::Vec4 baseColor, float metallic, float roughness)
    {
        auto *data = this->_objects[objectHandle];
        PbrMaterialUniforms materialUniforms;
        materialUniforms.BaseColor = baseColor;
        materialUniforms.Metallic = metallic;
        materialUniforms.Roughness = roughness;
        std::get<PbrUniformData>(data->Uniforms).MaterialUniforms = materialUniforms;

        data->UniformsDirty = true;
    }

    void Renderer::Render(WGPUTextureView windowView, Camera &cam)
    {
        this->_cameraUniforms.ViewMatrix = cam.GetViewMatrix();
        this->_cameraUniforms.ProjectionMatrix = cam.GetProjectionMatrix();
        this->_cameraUniforms.Position = cam.Position;
        wgpuQueueWriteBuffer(
            this->_ctx.Queue,
            this->_cameraUniformBuffer,
            0,
            &this->_cameraUniforms,
            sizeof(CameraUniforms));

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

        WGPURenderPassDepthStencilAttachment depthStencilAttachment = {
            /*.nextInChain=*/nullptr,
            /*.view=*/this->_depthTextureView,
            /*.depthLoadOp=*/WGPULoadOp_Clear,
            /*.depthStoreOp=*/WGPUStoreOp_Store,
            /*.depthClearValue=*/1.0f,
            /*.depthReadOnly=*/false,
            /*.stencilLoadOp=*/WGPULoadOp_Undefined,
            /*.stencilStoreOp=*/WGPUStoreOp_Undefined,
            /*.stencilClearValue=*/0,
            /*.stencilReadOnly=*/false,
        };

        WGPURenderPassDescriptor renderPassDescriptor = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Texture render pass"),
            /*.colorAttachmentCount=*/1,
            /*.colorAttachments=*/&renderPassColorAttachment,
            /*.depthStencilAttachment=*/&depthStencilAttachment,
            /*.occlusionQuerySet=*/nullptr,
            /*.timestampWrites=*/nullptr,
        };
        WGPURenderPassEncoder renderPass = wgpuCommandEncoderBeginRenderPass(encoder, &renderPassDescriptor);

        wgpuRenderPassEncoderSetBindGroup(renderPass, 0, this->_cameraBindGroup, 0, nullptr);
        for (const auto &objectHandle : this->_objects)
        {
            ObjectData *objectData = this->_objects[objectHandle];
            GpuMesh *objectMesh = nullptr;
            if (objectData->Mesh.GetData(&objectMesh) == Pretop::Asset::AssetResult::Success)
            {
                if (std::holds_alternative<PlainObjectUniformData>(objectData->Uniforms))
                {
                    PlainObjectUniformData plainObjectUniforms = std::get<PlainObjectUniformData>(objectData->Uniforms);

                    if (objectData->UniformsDirty)
                    {
                        wgpuRenderPassEncoderSetPipeline(renderPass, this->_plainObjectState.Pipeline);
                        wgpuQueueWriteBuffer(
                            this->_ctx.Queue,
                            plainObjectUniforms.UniformBuffer,
                            0,
                            &plainObjectUniforms.UniformData,
                            sizeof(PlainObjectUniforms));
                        objectData->UniformsDirty = false;
                    }

                    wgpuRenderPassEncoderSetVertexBuffer(
                        renderPass, 0, objectMesh->VertexBuffer, 0, wgpuBufferGetSize(objectMesh->VertexBuffer));
                    wgpuRenderPassEncoderSetIndexBuffer(
                        renderPass, objectMesh->IndexBuffer, objectMesh->IndexFormat, 0, wgpuBufferGetSize(objectMesh->IndexBuffer));
                    wgpuRenderPassEncoderSetBindGroup(renderPass, 1, plainObjectUniforms.BindGroup, 0, nullptr);

                    int indexSize = objectMesh->IndexFormat == WGPUIndexFormat_Uint16 ? sizeof(uint16_t) : sizeof(uint32_t);
                    wgpuRenderPassEncoderDrawIndexed(
                        renderPass, wgpuBufferGetSize(objectMesh->IndexBuffer) / indexSize, 1, 0, 0, 0);
                }
                else if (std::holds_alternative<PbrUniformData>(objectData->Uniforms))
                {
                    wgpuRenderPassEncoderSetPipeline(renderPass, this->_pbrState.Pipeline);
                    PbrUniformData pbrUniforms = std::get<PbrUniformData>(objectData->Uniforms);

                    if (objectData->UniformsDirty)
                    {
                        wgpuQueueWriteBuffer(
                            this->_ctx.Queue,
                            pbrUniforms.ObjectBuffer,
                            0,
                            &pbrUniforms.ObjectUniforms,
                            sizeof(PbrObjectUniforms));

                        wgpuQueueWriteBuffer(
                            this->_ctx.Queue,
                            pbrUniforms.MaterialBuffer,
                            0,
                            &pbrUniforms.MaterialUniforms,
                            sizeof(PbrMaterialUniforms));

                        objectData->UniformsDirty = false;
                    }

                    wgpuRenderPassEncoderSetVertexBuffer(
                        renderPass, 0, objectMesh->VertexBuffer, 0, wgpuBufferGetSize(objectMesh->VertexBuffer));
                    wgpuRenderPassEncoderSetIndexBuffer(
                        renderPass, objectMesh->IndexBuffer, objectMesh->IndexFormat, 0, wgpuBufferGetSize(objectMesh->IndexBuffer));
                    wgpuRenderPassEncoderSetBindGroup(renderPass, 1, pbrUniforms.ObjectBindGroup, 0, nullptr);
                    wgpuRenderPassEncoderSetBindGroup(renderPass, 2, pbrUniforms.MaterialBindGroup, 0, nullptr);

                    int indexSize = objectMesh->IndexFormat == WGPUIndexFormat_Uint16 ? sizeof(uint16_t) : sizeof(uint32_t);
                    wgpuRenderPassEncoderDrawIndexed(
                        renderPass, wgpuBufferGetSize(objectMesh->IndexBuffer) / indexSize, 1, 0, 0, 0);
                }
            }
        }

        wgpuRenderPassEncoderEnd(renderPass);
        wgpuRenderPassEncoderRelease(renderPass);

        WGPUCommandBufferDescriptor cmdBufferDescriptor = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Render command buffer"),
        };
        WGPUCommandBuffer commandBuffer = wgpuCommandEncoderFinish(encoder, &cmdBufferDescriptor);

        wgpuQueueSubmit(this->_ctx.Queue, 1, &commandBuffer);

        wgpuCommandEncoderRelease(encoder);
    }

    bool Renderer::PollReady()
    {
        bool pbrReady = _pollPbrShaderReady();
        bool plainReady = _pollPlainObjectShaderReady();
        return pbrReady && plainReady;
    }

    void Renderer::_initializePlainObjectRenderPipeline(WGPUShaderModule shaderModule)
    {
        WGPUBindGroupLayout bindGroupLayouts[2] = {this->_cameraBindGroupLayout, this->_plainObjectState.ObjectBindGroupLayout};

        WGPUPipelineLayoutDescriptor pipelineLayoutDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("Plain object pipeline layout"),
            /*.bindGroupLayoutCount=*/2,
            /*.bindGroupLayouts=*/bindGroupLayouts,
            /*.immediateSize=*/0};

        WGPUPipelineLayout pipelineLayout = wgpuDeviceCreatePipelineLayout(this->_ctx.Device, &pipelineLayoutDesc);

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

        WGPUDepthStencilState depthStencilState = {
            /*.nextInChain=*/nullptr,
            /*.format=*/this->_depthTextureFormat,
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
        this->_plainObjectState.Pipeline = wgpuDeviceCreateRenderPipeline(this->_ctx.Device, &pipelineDesc);
    }

    void Renderer::_initializePbrRenderPipeline(WGPUShaderModule shaderModule)
    {
        WGPUBindGroupLayout bindGroupLayouts[3] = {
            this->_cameraBindGroupLayout,
            this->_pbrState.ObjectBindGroupLayout,
            this->_pbrState.MaterialBindGroupLayout,
        };

        WGPUPipelineLayoutDescriptor pipelineLayoutDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("PBR pipeline layout"),
            /*.bindGroupLayoutCount=*/3,
            /*.bindGroupLayouts=*/bindGroupLayouts,
            /*.immediateSize=*/0};

        WGPUPipelineLayout pipelineLayout = wgpuDeviceCreatePipelineLayout(this->_ctx.Device, &pipelineLayoutDesc);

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

        WGPUDepthStencilState depthStencilState = {
            /*.nextInChain=*/nullptr,
            /*.format=*/this->_depthTextureFormat,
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

        WGPURenderPipelineDescriptor pipelineDesc = {
            /*.nextInChain=*/nullptr,
            /*.label=*/wgpuStr("PBR pipeline"),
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
        this->_pbrState.Pipeline = wgpuDeviceCreateRenderPipeline(this->_ctx.Device, &pipelineDesc);
    }

    WGPUBindGroupLayout Renderer::_createCameraBindGroupLayout()
    {
        WGPUBindGroupLayoutEntry bindingLayoutEntry = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        bindingLayoutEntry.binding = 0;
        bindingLayoutEntry.buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntry.buffer.minBindingSize = sizeof(CameraUniforms);
        bindingLayoutEntry.buffer.hasDynamicOffset = false;
        bindingLayoutEntry.visibility = WGPUShaderStage_Vertex | WGPUShaderStage_Fragment;

        WGPUBindGroupLayoutDescriptor bindGroupLayoutDesc{};
        bindGroupLayoutDesc.nextInChain = nullptr;
        bindGroupLayoutDesc.label = wgpuStr("Camera bind group layout");
        bindGroupLayoutDesc.entryCount = 1;
        bindGroupLayoutDesc.entries = &bindingLayoutEntry;

        return wgpuDeviceCreateBindGroupLayout(this->_ctx.Device, &bindGroupLayoutDesc);
    }

    WGPUBindGroupLayout Renderer::_createObjectBindGroupLayout()
    {
        WGPUBindGroupLayoutEntry bindingLayoutEntry = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        bindingLayoutEntry.binding = 0;
        bindingLayoutEntry.buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntry.buffer.minBindingSize = sizeof(PlainObjectUniforms);
        bindingLayoutEntry.buffer.hasDynamicOffset = false;
        bindingLayoutEntry.visibility = WGPUShaderStage_Vertex;

        WGPUBindGroupLayoutDescriptor bindGroupLayoutDesc{};
        bindGroupLayoutDesc.nextInChain = nullptr;
        bindGroupLayoutDesc.label = wgpuStr("Object bind group layout");
        bindGroupLayoutDesc.entryCount = 1;
        bindGroupLayoutDesc.entries = &bindingLayoutEntry;

        return wgpuDeviceCreateBindGroupLayout(this->_ctx.Device, &bindGroupLayoutDesc);
    }

    WGPUBindGroupLayout Renderer::_createPbrBindGroupLayout()
    {
        WGPUBindGroupLayoutEntry bindingLayoutEntry = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        bindingLayoutEntry.binding = 0;
        bindingLayoutEntry.buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntry.buffer.minBindingSize = sizeof(PbrObjectUniforms);
        bindingLayoutEntry.buffer.hasDynamicOffset = false;
        bindingLayoutEntry.visibility = WGPUShaderStage_Vertex;

        WGPUBindGroupLayoutDescriptor bindGroupLayoutDesc{};
        bindGroupLayoutDesc.nextInChain = nullptr;
        bindGroupLayoutDesc.label = wgpuStr("PBR bind group layout");
        bindGroupLayoutDesc.entryCount = 1;
        bindGroupLayoutDesc.entries = &bindingLayoutEntry;

        return wgpuDeviceCreateBindGroupLayout(this->_ctx.Device, &bindGroupLayoutDesc);
    }

    WGPUBindGroupLayout Renderer::_createPbrMaterialBindGroupLayout()
    {
        WGPUBindGroupLayoutEntry bindingLayoutEntry = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        bindingLayoutEntry.binding = 0;
        bindingLayoutEntry.buffer.type = WGPUBufferBindingType_Uniform;
        bindingLayoutEntry.buffer.minBindingSize = sizeof(PbrMaterialUniforms);
        bindingLayoutEntry.buffer.hasDynamicOffset = false;
        bindingLayoutEntry.visibility = WGPUShaderStage_Vertex | WGPUShaderStage_Fragment;

        WGPUBindGroupLayoutDescriptor bindGroupLayoutDesc{};
        bindGroupLayoutDesc.nextInChain = nullptr;
        bindGroupLayoutDesc.label = wgpuStr("PBR material bind group layout");
        bindGroupLayoutDesc.entryCount = 1;
        bindGroupLayoutDesc.entries = &bindingLayoutEntry;

        return wgpuDeviceCreateBindGroupLayout(this->_ctx.Device, &bindGroupLayoutDesc);
    }

    bool Renderer::_pollPbrShaderReady()
    {
        if (this->_pbrState.ShaderLoaded)
        {
            return true;
        }

        Pretop::RHI::Shader *shader;
        auto result = this->_pbrState.ShaderRef.GetData(&shader);
        if (result != Asset::AssetResult::Success)
        {
            if (result != Asset::AssetResult::NotReady)
            {
                std::cout << this->_pbrState.ShaderRef.GetError() << std::endl;
            }
            return false;
        }

        this->_initializePbrRenderPipeline(shader->WgpuShader);
        this->_pbrState.ShaderLoaded = true;
        return true;
    }

    bool Renderer::_pollPlainObjectShaderReady()
    {
        if (this->_plainObjectState.ShaderLoaded)
        {
            return true;
        }
        Pretop::RHI::Shader *shader;
        auto result = this->_plainObjectState.ShaderRef.GetData(&shader);
        if (result != Asset::AssetResult::Success)
        {
            if (result != Asset::AssetResult::NotReady)
            {
                std::cout << this->_plainObjectState.ShaderRef.GetError() << std::endl;
            }
            return false;
        }
        this->_plainObjectState.ShaderLoaded = true;
        this->_initializePlainObjectRenderPipeline(shader->WgpuShader);
        return true;
    }

    Renderer::PlainObjectUniforms Renderer::_createObjectUniforms(Math::Vec3 position, Math::Euler rotation, float scale)
    {
        Math::Mat4x4 transformMat = Math::Mat4x4::Transform(position.X, position.Y, position.Z);
        Math::Mat4x4 rotateMat = rotation.ToMatrix();
        Math::Mat4x4 scaleMat = Math::Mat4x4::Scale(scale);
        PlainObjectUniforms uniforms = {
            /* .ModelMatrix= */ transformMat * rotateMat * scaleMat,
            /* .Color= */ 0,
            /* .Time= */ 0,
        };
        return uniforms;
    }
}
