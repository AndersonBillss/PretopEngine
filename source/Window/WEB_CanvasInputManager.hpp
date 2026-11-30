#pragma once
#include <emscripten/html5.h>
#include "InputManager.hpp"

namespace Pretop::Window
{
    class CanvasInputManager : public InputManager
    {
    public:
        CanvasInputManager();
        ~CanvasInputManager() override;

        bool IsDown(Key key) override;
        bool IsPressed(Key key) override;
        bool IsReleased(Key key) override;

        Math::Vec2 MouseDelta() override;

        void Pump() override;

    private:
        static bool _onKeyDown(int eventType, const EmscriptenKeyboardEvent *event, void *userData);
        static bool _onKeyUp(int eventType, const EmscriptenKeyboardEvent *event, void *userData);

        static bool _cursorPositionCallback(int eventType,
                                            const EmscriptenMouseEvent *event,
                                            void *userData);

        std::unordered_set<Key> _capturedPressed;
        std::unordered_set<Key> _capturedReleased;

        std::unordered_set<Key> _pressed;
        std::unordered_set<Key> _released;
        std::unordered_set<Key> _held;

        Math::Vec2 _cursorDelta = {0, 0};
        uint32_t _framesSinceCameraMovement = 0;
    };
} // namespace name
