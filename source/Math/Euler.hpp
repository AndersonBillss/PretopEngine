#pragma once
#include "Linalg/Mat4x4.hpp"

namespace Pretop::Math
{
    struct Euler
    {
        float X; // Pitch
        float Y; // Roll
        float Z; // Yaw

        Mat4x4 ToMatrix();
    };
} // namespace Pretop::Math
