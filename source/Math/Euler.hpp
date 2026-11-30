#pragma once
#include "Linalg/Mat4x4.hpp"

namespace Pretop::Math
{
    struct Euler
    {
        float X; // Pitch
        float Y; // Yaw
        float Z; // Roll

        Mat4x4 ToMatrix();
    };
} // namespace Pretop::Math
