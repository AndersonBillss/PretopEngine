#include "../Math/Linalg/Vec3.hpp"
#include "../Math/Linalg/Mat4x4.hpp"
#include "../Math/Euler.hpp"

namespace Pretop::Rendering
{
    struct Camera
    {
        Math::Vec3 Position;
        Math::Euler Rotation;

        float NearPlane;
        float FarPlane;

        float VerticalFov;
        float AspectRatio;

        Math::Mat4x4 GetViewMatrix();
        Math::Mat4x4 GetProjectionMatrix();
    };
}