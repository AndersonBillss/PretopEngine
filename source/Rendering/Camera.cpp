#include "Camera.hpp"

namespace Pretop::Rendering
{
    Math::Mat4x4 Camera::GetViewMatrix()
    {
        Math::Euler adjustedAngle = this->Rotation;
        adjustedAngle.Z += 90 * Math::Deg2Rad;
        Math::Mat4x4 rotation = this->Rotation.ToMatrix();
        Math::Mat4x4 translation = Math::Mat4x4::Transform(this->Position.X, this->Position.Y, this->Position.Z);
        return rotation * translation;
    }

    Math::Mat4x4 Camera::GetProjectionMatrix()
    {
        return Math::Mat4x4::Perspective(
            this->NearPlane, this->FarPlane, this->VerticalFov, this->AspectRatio);
    }
}