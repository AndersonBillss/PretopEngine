#include "CameraController.hpp"
#include <cmath>

namespace Pretop::Controllers
{
    const float speed = 2;
    CameraController::CameraController(Rendering::Camera *cam, Pretop::Window::Window *window)
    {
        this->_cam = cam;
        this->_window = window;
    }

    void CameraController::Process(double dt)
    {
        if (this->_window->Input->IsPressed(Pretop::Window::Key::E))
        {
            if (this->_window->IsCursorEnabled())
            {
                this->_window->DisableCursor();
            }
            else
            {
                this->_window->EnableCursor();
            }
        }

        if (this->_window->Input->IsDown(Pretop::Window::Key::D))
        {
            this->_cam->Position.X -= speed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::A))
        {
            this->_cam->Position.X += speed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::W))
        {
            this->_cam->Position.Y -= speed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::S))
        {
            this->_cam->Position.Y += speed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::Space))
        {
            this->_cam->Position.Z -= speed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::LeftShift))
        {
            this->_cam->Position.Z += speed * dt;
        }

        this->_cam->Rotation.Z += this->_window->Input->MouseDelta().X * 0.001;
        this->_cam->Rotation.X -= this->_window->Input->MouseDelta().Y * 0.001;
    }
}