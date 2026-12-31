#pragma once
#include "Window.hpp"
#include "NATIVE_GlfwInputManager.hpp"
#include <GLFW/glfw3.h>
#include <string>

namespace Pretop::Window
{
    class GlfwWindow : public Window
    {
    public:
        ~GlfwWindow() override;
        GlfwWindow(unsigned int width, unsigned int height, std::string title);
        GlfwWindow(std::string title);

        void SetOnTick(Window::TickCallback callback) override;
        void SetOnExit(Window::ExitCallback callback) override;
        void SetOnResize(ResizeCallback callback) override;
        void Run() override;
        bool IsInitialized() override;
        WGPUSurface GetSurface(WGPUInstance instance) override;

        void DisableCursor() override;
        void EnableCursor() override;
        bool IsCursorEnabled() override;

    private:
        static void _onGlfwResize(GLFWwindow *_window, int width, int height);

        Window::TickCallback _onTick;
        Window::ExitCallback _onExit;
        Window::ResizeCallback _onResize;
        GLFWwindow *_window;
    };
} // namespace Pretop::Window
