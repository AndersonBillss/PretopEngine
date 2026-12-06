# Project Design: `LoadModel`

This diagram is scoped to the `LoadModel` demo. Every arrow points from a component to an abstraction or component it depends on; it does not describe runtime call or data flow.

```mermaid
flowchart TD
    subgraph Demo[LoadModel demo dependencies]
        LoadModel[LoadModel]
        CameraController[CameraController]
        Camera[Camera]
        Renderer[Renderer]
        JobSystem[JobSystem]
    end

    subgraph Platform[Window and input]
        WindowFactory[WindowFactory]
        Window[Window interface]
        Input[InputManager interface]
        NativeWindow[GLFW window and input implementation]
        WebWindow[Canvas window and input implementation]
    end

    subgraph Assets[Asset management and loading]
        AssetManagerFactory[AssetManagerFactory]
        AssetManager[AssetManager]
        AssetLoaderFactory[AssetLoaderFactory]
        AssetLoader[AssetLoader interface]
        NativeLoader[Native asset loader]
        WebLoader[Web asset loader]
        Catalog[Generated asset catalog]
        Builders[Asset builders]
        GLB[GLB parser and model data]
        GpuMesh[GpuMesh asset]
        ShaderBuilder[Shader module asset builder]
        WGSL[WGSL shader asset]
    end

    subgraph Graphics[Graphics]
        Application[Application]
        GraphicsContext[GraphicsContext]
        Shader[Shader helper]
        WebGPU[WebGPU API]
        Backend[Platform graphics API backend]
    end

    LoadModel --> Application
    LoadModel --> WindowFactory
    LoadModel --> Window
    LoadModel --> AssetManagerFactory
    LoadModel --> AssetLoaderFactory
    LoadModel --> Catalog
    LoadModel --> JobSystem
    LoadModel --> Renderer
    LoadModel --> CameraController
    LoadModel --> Camera

    WindowFactory --> Window
    WindowFactory -->|platform selected at build time| NativeWindow
    WindowFactory -->|platform selected at build time| WebWindow
    Window --> Input
    CameraController --> Window
    CameraController --> Input
    CameraController --> Camera

    AssetManagerFactory --> AssetManager
    AssetLoaderFactory --> AssetLoader
    AssetLoaderFactory -->|platform selected at build time| NativeLoader
    AssetLoaderFactory -->|platform selected at build time| WebLoader
    NativeLoader --> AssetLoader
    WebLoader --> AssetLoader
    AssetManager --> AssetLoader
    AssetManager --> Builders
    AssetManager --> JobSystem
    Builders --> GLB
    Builders --> GpuMesh
    Builders --> ShaderBuilder
    ShaderBuilder --> Shader
    ShaderBuilder --> WGSL

    Renderer --> AssetManager
    Renderer --> GpuMesh
    Renderer --> Camera
    Renderer --> GraphicsContext
    Renderer --> WebGPU
    Application --> Window
    Application --> GraphicsContext
    Application --> WebGPU
    Shader --> GraphicsContext
    Shader --> WebGPU
    WebGPU --> Backend

    classDef demo fill:#e8f3ff,stroke:#3478b8,color:#111;
    classDef interface fill:#eaf6ea,stroke:#508250,color:#111;
    classDef active fill:#fff4d6,stroke:#b58a26,color:#111;
    classDef unused fill:#f1f1f1,stroke:#888,color:#444,stroke-dasharray:5 5;
    class LoadModel,CameraController,Camera,Renderer,JobSystem demo;
    class Window,Input,AssetLoader interface;
    class Application,GraphicsContext,Shader,WebGPU,Backend,WindowFactory,NativeWindow,WebWindow,AssetManagerFactory,AssetManager,AssetLoaderFactory,NativeLoader,WebLoader,Catalog,Builders,GLB,GpuMesh,ShaderBuilder,WGSL active;
```

`LoadModel` relies on the shared `Window` abstraction; the factory selects the GLFW or canvas implementation for the target platform. The controller uses the shared window and input interfaces. Asset loading follows the same pattern: `AssetLoaderFactory` selects the native or web loader, while `AssetManager` and its builders manage loading and asset creation.

`Renderer` uses WebGPU directly. `RHI::Application` and `RHI::Shader` are in use for application/surface setup and WGSL shader-module creation; the other RHI resource and command abstractions are not currently used by `Renderer`. WebGPU chooses or provides the platform graphics API backend.
