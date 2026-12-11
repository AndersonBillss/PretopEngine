# Pretop Engine Project Report

## Project Summary

Pretop engine is a 3D game engine built to run on both web and native builds. It uses Dawn, Google's open-source implementation of WebGPU for graphics, GLFW for windowing and input for native applications, and browser APIs for windowing and input on web.

## Diagrams

### Shared engine and platform-specific implementations

```mermaid
flowchart LR
    Demo[Engine demo] --> App[Application and Renderer]
    App --> Assets[Shared AssetManager]
    App --> Graphics[WebGPU renderer]
    App --> WindowFactory[WindowFactory]
    Assets --> LoaderFactory[AssetLoaderFactory]

    WindowFactory --> NativeWindow[Native window and input<br/>GLFW]
    WindowFactory --> WebWindow[Web window and input<br/>Canvas]
    LoaderFactory --> NativeLoader[Native file loader]
    LoaderFactory --> WebLoader[Web fetch loader]

    Graphics --> NativeBackend[Native WebGPU<br/>Dawn]
    Graphics --> BrowserBackend[Browser WebGPU]
```

The engine shares its renderer and asset manager across targets. Factories select platform implementations for windows, input, and asset byte loading; WebGPU uses a native Dawn backend or the browser backend.

### Asset loading and GPU mesh creation

```mermaid
sequenceDiagram
    participant Demo
    participant Manager as AssetManager
    participant Loader as Platform AssetLoader
    participant Builder as GpuMeshAssetBuilder
    participant GPU as WebGPU Device

    Demo->>Manager: LoadGpuMesh(assetId)
    Manager->>Manager: Reuse cached entry or create builder
    Manager->>Loader: ReadFile(assetId)
    Loader->>Builder: Deliver asset bytes
    Builder->>Builder: Parse GLB positions, normals, and indices
    Loader-->>Manager: Complete asynchronous load
    Manager->>Builder: FinalizeLoadStep()
    Builder->>GPU: Create and fill vertex/index buffers
    Manager-->>Demo: Reference becomes ready or failed
```

### Per-frame rendering flow

```mermaid
flowchart TD
    Frame[Application frame] --> Ready{Shaders ready?}
    Ready -->|No| Wait[Wait for asset completions]
    Ready -->|Yes| Camera[Update camera uniforms]
    Camera --> Encode[Create command encoder and render pass]
    Encode --> Objects[For each ready mesh]
    Objects --> Bind[Bind pipeline, vertex/index buffers,<br/>object and material uniforms]
    Bind --> Draw[Draw indexed mesh]
    Draw --> More{More meshes?}
    More -->|Yes| Objects
    More -->|No| Submit[Finish command buffer and submit queue]
    Submit --> Surface[Present rendered frame]
```

The renderer uses separate object and material uniform bind groups for PBR draws. It submits the encoded render pass once all ready meshes have been issued.


## Demo Video

[Link to video](demo.mp4)

<video controls width="640">
  <source src="demo.mp4" type="video/mp4">
  Your browser does not support the video tag.
</video>

## What Did I Learn

1. **Don't abstract too early.** When I started working on this game engine, I immediately abstracted WebGPU functionality when things got messy. I put this early abstraction in a rendering hardware interface (RHI) layer which would provide a simpler interface to work with complex WebGPU objects. However, I was guessing on what sorts of structures would be used in the future and focusing on reducing WebGPU headache for a speicific demo rather than building a robust system. Therefore, when I needed more control over graphics, my RHI proved to be pretty much useless because I abstracted things that my system needed access to. I learned to be a little bit more patient while learning a system before I make abstractions. Having messy code inside large functions isn't ideal, but it is much easier to refactor than a bunch of poorly made classes.

2. **How graphics pipelines work.** A graphics pipeline is a list of programmable and fixed-function steps that allows computers to quickly draw stuff. You write code in the vertex shader to turn world-space vertices into screen-space coordinates, the GPU applies perspective division and interpolates vertex data while emitting a bunch of fragments, which are basically candidate pixels. You also write a fragment shader to compute the final color of the pixels. The GPU then cuts out pixels hidden by other pixels and writes the pixels into the attached texture. To create a pipeline in WebGPU, you have to explicitly provide the layout of the pipeline using c-style structs. You then bind data to the pipeline and issue a draw call. These commands are batched in a command encoder so you can submit the commands all at once.

3. **How to make systems with swappable components.** To work across all major operating systems as well as on web, you have to write code to adapt your project to different systems. I made heavy use of interfaces with several implementations. For example, I made an asset loader that loads bytes differently whether you compile for web builds or for native builds. I also created a window class with an input subclass. Both of these had to be adapted to work on web and native builds as well. I learned how to do this in C++, as well as how to design factory functions that can swap the implementation they use depending on which target I am building for. This taught me a lot about how to design systems that work while using external APIs that look different under the hood.

## AI

My project doesn't integrate with AI, but I did use some AI while building this game engine. 90% of the code in this project is hand-written. I understand the importance of using AI, but I use AI a lot at my job and for other school projects. I wanted to balance AI with learning the fundamentals of programming well, so I don't regret holding back from using AI here. I used AI for a few of my game engine components. For example, my Web implementation of AssetLoader is entirely AI-generated. I gave Codex specific guidelines and asked it to build out this class. I read over the code to review, making sure it did what I asked. I also used AI for debugging. This project has thousands of lines of manually written code, and one incorrect character can break the entire thing. So after refactors and feature additions, things would break very often. I occasionally used AI to help me identify these spots if they weren't obvious at first. I also heavily used AI to implement the PBR Fragment Shader itself. I will go back through and make sure I understand everything, but I was running short on time and I needed a basic PBR system to hit my goals.

## Why is Your Project Interesting to You?

I have always wanted to make a game some day. However, I didn't love using game engines. I thought there were a lot of things I didn't quite understand and I had an urge to figure out what goes on under the hood. Game engines are super complex, so it is also a fantastic personal project to show potential employers my skills. I also like working on bigger projects. A game engine can be a gigantic project. Godot, a popular open-source game engine has thousands of contributors who have worked since 2014, and they are still adding new features! Overall, the graphics world has fascinated me for a long time. I have been working on this project for over 11 months, and I have no intention to stop! 

## Failover strategy

When my game engine loads an asset, there are several potential reasons it can fail. For example, an asset could fail being parsed, it could not exist, internet connection could be gone on Web, etc. To load an asset in my game engine, you have to request a reference to that asset from the AssetManager. The AssetManager keeps one version of that asset in-memory and allows multiple references to point towards it. When a user requests an asset, the AssetManager accepts a pointer to a pointer of the requested asset and it returns an error. If an asset reference is deleted, it has the incorrect type, or if there is an error occurred while loading the asset, the pointer to the asset data is left unchanged and an error is returned. Otherwise, the AssetManager will set the memory at the passed-in pointer to a pointer to an asset. This sounds sort of confusing, but it is a common pattern and it makes this logic pretty concise. So my game engine never touches asset bytes if assets fail to load.

## Performance and Scaling

This is one spot my project could be improved. Although it uses WebGPU to draw graphics quickly for huge numbers of pixels, my game engine uses a naive approach to drawing objects. It re-binds data and draws for every single mesh I want to draw. In an actual game engine, a bunch of objects are stored in a buffer and a number of different techniques can be used to draw all of those things at once with one draw call. For right now, adding this behavior is premature; I haven't run into issues with the overhead/latency of dispatching several draw calls. But in the future, I will want to add them. My asset loading and management techniques, however, are very quick. They load and parse assets on worker threads and they use a special record table class I designed to reduce the overhead of requesting memory over and over.

## Concurrency

I implemented a job system in my game engine which keeps a pool of worker threads and a queue of jobs. This makes it super fast to schedule a task to be run on a different thread without having to spin up a new thread. My job system notifies workers when work enters the work queue, then those workers process job callbacks and store the results in a completion queue, which is then pumped to call completion events. My AssetLoader and AssetManager also take full advantge of this multithreaded capability. My native version of AssetLoader reads files on a thread so it doesn't block important rendering work. The web version uses HTTP to fetch assets, which is already asynchronous, so it wouldn't make sense to use a thread there. My AssetManager class also leverages the job system by passing its work as a callback to the AssetLoader. I have AssetBuilder classes to parse out asset data which always have a load function that runs on a worker thread and a completion function that runs on the main thread. This way, thread-safe work can be done concurrently while work that isn't safe to run on a thread can be run later.
