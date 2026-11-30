#pragma once
#include "InputManager.hpp"
#include <GLFW/glfw3.h>

namespace Pretop::Window
{
    class GlfwInputManager : public InputManager
    {
    public:
        GlfwInputManager(GLFWwindow *window);

        bool IsDown(Key key) override;
        bool IsPressed(Key key) override;
        bool IsReleased(Key key) override;

        Math::Vec2 MouseDelta() override;

        void Pump() override;

    private:
        static void _cursorPositionCallback(GLFWwindow* window, double x, double y);

        GLFWwindow *_window;

        std::unordered_set<Key> _heldDownThisFrame;
        std::unordered_set<Key> _pressedThisFrame;
        std::unordered_set<Key> _releasedThisFrame;

        Math::Vec2 _lastFrameCursorPosition = {0, 0};
        Math::Vec2 _cursorPosition = {0, 0};
        Math::Vec2 _cursorDelta = {0, 0};
    };
} // namespace name
