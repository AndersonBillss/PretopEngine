#include "CameraController.hpp"
#include <cmath>

namespace Pretop::Controllers
{
    Math::Vec3 GetForwardVector(Math::Euler euler)
    {
        const float cx = std::cos(euler.X);
        const float sx = std::sin(euler.X);
        const float cy = std::cos(euler.Y);
        const float sy = std::sin(euler.Y);
        const float cz = std::cos(euler.Z);
        const float sz = std::sin(euler.Z);

        return Math::Vec3{
            -(cz * sy * cx + sz * sx),
            -(sz * sy * cx - cz * sx),
            -(cy * cx)};
    }

    const float slowSpeed = 2;
    const float fastSpeed = 8;
    CameraController::CameraController(Rendering::Camera *cam, Pretop::Window::Window *window)
    {
        this->_cam = cam;
        this->_window = window;
        window->DisableCursor();
    }

    void CameraController::Process(double dt)
    {
        if (this->_window->Input->IsPressed(Pretop::Window::Key::E))
        {
            if (this->_window->IsCursorEnabled())
            {
                this->_controlsEnabled = true;
                this->_window->DisableCursor();
            }
            else
            {
                this->_controlsEnabled = false;
                this->_window->EnableCursor();
            }
        }

        if (!_controlsEnabled)
        {
            return;
        }

        float actualSpeed = slowSpeed;

        if (this->_window->Input->IsDown(Pretop::Window::Key::LeftControl))
        {
            actualSpeed = fastSpeed;
        }

        Math::Vec3 forwardVector = GetForwardVector(this->_cam->Rotation);
        Math::Vec2 forward = Math::Vec2{forwardVector.X, forwardVector.Y};
        if (forward.X == 0 && forward.Y == 0)
        {
            forward.Y = 1;
        }
        forward.Normalize();

        if (this->_window->Input->IsDown(Pretop::Window::Key::D))
        {
            this->_cam->Position.X += forward.Y * actualSpeed * dt;
            this->_cam->Position.Y -= forward.X * actualSpeed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::A))
        {
            this->_cam->Position.X -= forward.Y * actualSpeed * dt;
            this->_cam->Position.Y += forward.X * actualSpeed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::W))
        {
            this->_cam->Position.X -= forward.X * actualSpeed * dt;
            this->_cam->Position.Y -= forward.Y * actualSpeed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::S))
        {
            this->_cam->Position.X += forward.X * actualSpeed * dt;
            this->_cam->Position.Y += forward.Y * actualSpeed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::LeftShift))
        {
            this->_cam->Position.Z -= actualSpeed * dt;
        }
        if (this->_window->Input->IsDown(Pretop::Window::Key::Space))
        {
            this->_cam->Position.Z += actualSpeed * dt;
        }

        this->_cam->Rotation.Z += this->_window->Input->MouseDelta().X * 0.001;
        this->_cam->Rotation.X -= this->_window->Input->MouseDelta().Y * 0.001;

        if (this->_cam->Rotation.X > -0.0001)
        {
            this->_cam->Rotation.X = -0.0001;
        }
        if (this->_cam->Rotation.X < -Math::Pi + 0.0001)
        {
            this->_cam->Rotation.X = -Math::Pi + 0.0001;
        }
    }
}