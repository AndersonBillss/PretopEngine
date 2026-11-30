#pragma once
#include "../Rendering/Camera.hpp"
#include "../Window/InputManager.hpp"

namespace Pretop::Controllers
{
    class CameraController
    {
    public:
        CameraController(Rendering::Camera *cam, Window::InputManager *input);
        void Process(double dt);

    private:
        Rendering::Camera *_cam;
        Window::InputManager *_input;
    };
}
