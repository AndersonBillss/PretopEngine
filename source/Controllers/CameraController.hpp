#pragma once
#include "../Rendering/Camera.hpp"
#include "../Window/Window.hpp"

namespace Pretop::Controllers
{
    class CameraController
    {
    public:
        CameraController(Rendering::Camera *cam, Pretop::Window::Window *window);
        void Process(double dt);

    private:
        Rendering::Camera *_cam;
        Pretop::Window::Window *_window;
        bool _controlsEnabled = true;
    };
}
