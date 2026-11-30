#pragma once
#include "../Math/Linalg/Vec3.hpp"
#include "../Math/Linalg/Mat4x4.hpp"
#include "../Math/Euler.hpp"
#include "../Math/Constants.hpp"

namespace Pretop::Rendering
{
    struct Camera
    {
        Math::Vec3 Position = {0, 0, 0};
        Math::Euler Rotation = {0, 0, 0};

        float NearPlane = 0.1f;
        float FarPlane = 100.0f;

        float VerticalFov = 60.0f * Math::Deg2Rad;
        float AspectRatio = 640.0 / 480.0;

        Math::Mat4x4 GetViewMatrix();
        Math::Mat4x4 GetProjectionMatrix();
    };
}