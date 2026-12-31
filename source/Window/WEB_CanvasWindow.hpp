#pragma once
#include "Window.hpp"
#include <string>
#include <chrono>

namespace Pretop::Window
{
    extern "C" void pretop_canvas_resized(int width, int height);

    class CanvasWindow : public Window
    {
    public:
        ~CanvasWindow() override;
        CanvasWindow(unsigned int width, unsigned int height, std::string title);
        CanvasWindow(std::string title);

        void SetOnTick(Window::TickCallback callback) override;
        void SetOnExit(Window::ExitCallback callback) override;
        void SetOnResize(Window::ResizeCallback callback) override;
        void Run() override;
        bool IsInitialized() override;
        WGPUSurface GetSurface(WGPUInstance instance) override;

        void DisableCursor() override;
        void EnableCursor() override;
        bool IsCursorEnabled() override;

    private:
        friend void pretop_canvas_resized(int width, int height);

        bool _cursorShouldBeEnabled = false;
        Window::TickCallback _onTick;
        Window::ExitCallback _onExit;
        Window::ResizeCallback _onResize;
        std::chrono::time_point<std::chrono::steady_clock, std::chrono::steady_clock::duration> _lastFrame;
    };
} // namespace Pretop::Window
