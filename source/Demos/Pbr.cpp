#include <iostream>
#include <unordered_map>
#include <vector>
#include <memory>
#include <chrono>
#define _USE_MATH_DEFINES
#include <cmath>

#include "../SHARED_/GetAssetId.hpp"

#include "../Window/WindowFactory.hpp"

#include "../RHI/Application.hpp"
#include "../RHI/Shader.hpp"

#include "../Math/Linalg/Mat4x4.hpp"
#include "../Math/Constants.hpp"
#include "../Math/Euler.hpp"

#include "../Asset/GeneratedAssetCatalog.hpp"
#include "../Asset/AssetLoaderFactory.hpp"
#include "../Asset/AssetManagerFactory.hpp"
#include "../Core/JobSystem.hpp"

#include "../Rendering/Renderer.hpp"
#include "../Rendering/Camera.hpp"
#include "../Rendering/GpuMesh.hpp"

#include "../Controllers/CameraController.hpp"

namespace Pretop::Demos::Pbr
{
    using namespace Pretop::Asset;
    using namespace Pretop::Math;
    using namespace Pretop::RHI;
    using namespace Pretop::Window;

    const float speed = 2;

    struct DemoState
    {
        std::unique_ptr<Core::JobSystem> Jobs;
        std::unique_ptr<AssetManager> Assets;
        std::unique_ptr<Rendering::Renderer> Renderer;

        Core::Handle Model1Handle;
        Core::Handle Model2Handle;
        Core::Handle Model3Handle;
        Core::Handle Model4Handle;

        Pretop::Window::Window *Window;
        Rendering::Camera Camera;
        std::unique_ptr<Controllers::CameraController> Controller;

        float Seconds;
    };

    void Start(Application &application)
    {
        auto state = std::make_shared<DemoState>();
        state->Jobs = std::make_unique<Core::JobSystem>();
        state->Assets = AssetManagerFactory::CreateAssetManager(
            AssetLoaderFactory::CreateAssetLoader(
                state->Jobs.get(),
                std::move(Pretop::Asset::CreateGeneratedAssetCatalog())),
            application.GetGraphicsContext());

        std::unique_ptr<Pretop::Window::Window> window = WindowFactory::CreateWindow("My Window");
        state->Window = window.get();
        application.SetWindow(std::move(window));
        application.LogQueueCommands();

        state->Renderer = std::make_unique<Rendering::Renderer>(
            state->Assets.get(), application.GetGraphicsContext(), application.WindowViewFormat);

        auto mammothModel = state->Assets->LoadGpuMesh(
            Pretop::Utils::GetAssetId("models/woolly-mammoth-100k-4096_std.glb"));
        auto sphereModel = state->Assets->LoadGpuMesh(
            Pretop::Utils::GetAssetId("models/Sphere.glb"));
        auto cubeModel = state->Assets->LoadGpuMesh(
            Pretop::Utils::GetAssetId("models/Box.glb"));
        state->Model1Handle = state->Renderer->AddPbrObject(mammothModel);
        state->Model2Handle = state->Renderer->AddPbrObject(sphereModel);
        state->Model3Handle = state->Renderer->AddPbrObject(cubeModel);
        state->Model4Handle = state->Renderer->AddPbrObject(cubeModel);
        state->Renderer->SetPbrTransform(
            state->Model1Handle,
            Vec3{-1, -1, 0},
            Euler{90.0f * (float)Deg2Rad, state->Seconds, 0},
            0.5f);
        state->Renderer->SetPbrMaterial(
            state->Model1Handle,
            Vec4{0.5, 0.5, 1, 1},
            0.0,
            0.4);

        state->Renderer->SetPbrTransform(
            state->Model2Handle,
            Vec3{0, 1, 0.5f},
            Euler{90.0f * (float)Deg2Rad, 0, 0},
            0.2f);
        state->Renderer->SetPbrMaterial(
            state->Model2Handle,
            Vec4{0.75f, 1, 1, 1},
            1.0,
            0.2);

        state->Renderer->SetPbrTransform(
            state->Model3Handle,
            Vec3{1, 0, 0},
            Euler{90.0f * (float)Deg2Rad, 0, 0},
            0.5f);
        state->Renderer->SetPbrMaterial(
            state->Model3Handle,
            Vec4{1, 0, 0, 1},
            0.5f,
            0.6f);

        state->Renderer->SetPbrTransform(
            state->Model4Handle,
            Vec3{0, 0, 51},
            Euler{90.0f * (float)Deg2Rad, 0, 0},
            100);
        state->Renderer->SetPbrMaterial(
            state->Model4Handle,
            Vec4{1, 1, 1, 1},
            0.0f,
            1.0f);

        state->Controller = std::make_unique<Controllers::CameraController>(&state->Camera, state->Window);

        state->Window->SetOnResize([](unsigned int width, unsigned int height)
                                   { std::cout << "Width: " << width << std::endl
                                               << "Height: " << height << std::endl
                                               << std::endl; });

        application.Run(
            [state, &application](
                double dt,
                WGPUTextureView targetView)
            {
                state->Jobs->PumpMainThreadCompletions();
                if (!state->Renderer->PollReady())
                {
                    return;
                }

                state->Controller->Process(dt);
                state->Seconds += dt;

                state->Renderer->Render(targetView, state->Camera);
            });
    }

    int Begin()
    {
        std::cout << "Hello, WebGPU!!" << std::endl;
        Application::Create(Start);
        return 0;
    }
} // namespace Pretop::Demos
