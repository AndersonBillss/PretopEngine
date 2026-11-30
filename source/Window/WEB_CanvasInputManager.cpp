#include "WEB_CanvasInputManager.hpp"
#include <emscripten/dom_pk_codes.h>
#include <unordered_map>
#include <iostream>

namespace Pretop::Window
{
    const std::unordered_map<DOM_PK_CODE_TYPE, Key> EmscriptenToEngineKey = {
        {DOM_PK_UNKNOWN, Key::Unknown},

        {DOM_PK_SPACE, Key::Space},
        {DOM_PK_QUOTE, Key::Apostrophe},
        {DOM_PK_COMMA, Key::Comma},
        {DOM_PK_MINUS, Key::Minus},
        {DOM_PK_PERIOD, Key::Period},
        {DOM_PK_SLASH, Key::Slash},
        {DOM_PK_0, Key::D0},
        {DOM_PK_1, Key::D1},
        {DOM_PK_2, Key::D2},
        {DOM_PK_3, Key::D3},
        {DOM_PK_4, Key::D4},
        {DOM_PK_5, Key::D5},
        {DOM_PK_6, Key::D6},
        {DOM_PK_7, Key::D7},
        {DOM_PK_8, Key::D8},
        {DOM_PK_9, Key::D9},
        {DOM_PK_SEMICOLON, Key::Semicolon},
        {DOM_PK_EQUAL, Key::Equal},
        {DOM_PK_A, Key::A},
        {DOM_PK_B, Key::B},
        {DOM_PK_C, Key::C},
        {DOM_PK_D, Key::D},
        {DOM_PK_E, Key::E},
        {DOM_PK_F, Key::F},
        {DOM_PK_G, Key::G},
        {DOM_PK_H, Key::H},
        {DOM_PK_I, Key::I},
        {DOM_PK_J, Key::J},
        {DOM_PK_K, Key::K},
        {DOM_PK_L, Key::L},
        {DOM_PK_M, Key::M},
        {DOM_PK_N, Key::N},
        {DOM_PK_O, Key::O},
        {DOM_PK_P, Key::P},
        {DOM_PK_Q, Key::Q},
        {DOM_PK_R, Key::R},
        {DOM_PK_S, Key::S},
        {DOM_PK_T, Key::T},
        {DOM_PK_U, Key::U},
        {DOM_PK_V, Key::V},
        {DOM_PK_W, Key::W},
        {DOM_PK_X, Key::X},
        {DOM_PK_Y, Key::Y},
        {DOM_PK_Z, Key::Z},
        {DOM_PK_BRACKET_LEFT, Key::LeftBracket},
        {DOM_PK_BACKSLASH, Key::Backslash},
        {DOM_PK_BRACKET_RIGHT, Key::RightBracket},
        {DOM_PK_BACKQUOTE, Key::GraveAccent},
        {DOM_PK_INTL_BACKSLASH, Key::World1},
        {DOM_PK_INTL_YEN, Key::World2},

        {DOM_PK_ESCAPE, Key::Escape},
        {DOM_PK_ENTER, Key::Enter},
        {DOM_PK_TAB, Key::Tab},
        {DOM_PK_BACKSPACE, Key::Backspace},
        {DOM_PK_INSERT, Key::Insert},
        {DOM_PK_DELETE, Key::Delete},
        {DOM_PK_ARROW_RIGHT, Key::Right},
        {DOM_PK_ARROW_LEFT, Key::Left},
        {DOM_PK_ARROW_DOWN, Key::Down},
        {DOM_PK_ARROW_UP, Key::Up},
        {DOM_PK_PAGE_UP, Key::PageUp},
        {DOM_PK_PAGE_DOWN, Key::PageDown},
        {DOM_PK_HOME, Key::Home},
        {DOM_PK_END, Key::End},
        {DOM_PK_CAPS_LOCK, Key::CapsLock},
        {DOM_PK_SCROLL_LOCK, Key::ScrollLock},
        {DOM_PK_NUM_LOCK, Key::NumLock},
        {DOM_PK_PRINT_SCREEN, Key::PrintScreen},
        {DOM_PK_PAUSE, Key::Pause},

        {DOM_PK_F1, Key::F1},
        {DOM_PK_F2, Key::F2},
        {DOM_PK_F3, Key::F3},
        {DOM_PK_F4, Key::F4},
        {DOM_PK_F5, Key::F5},
        {DOM_PK_F6, Key::F6},
        {DOM_PK_F7, Key::F7},
        {DOM_PK_F8, Key::F8},
        {DOM_PK_F9, Key::F9},
        {DOM_PK_F10, Key::F10},
        {DOM_PK_F11, Key::F11},
        {DOM_PK_F12, Key::F12},
        {DOM_PK_F13, Key::F13},
        {DOM_PK_F14, Key::F14},
        {DOM_PK_F15, Key::F15},
        {DOM_PK_F16, Key::F16},
        {DOM_PK_F17, Key::F17},
        {DOM_PK_F18, Key::F18},
        {DOM_PK_F19, Key::F19},
        {DOM_PK_F20, Key::F20},
        {DOM_PK_F21, Key::F21},
        {DOM_PK_F22, Key::F22},
        {DOM_PK_F23, Key::F23},
        {DOM_PK_F24, Key::F24},

        {DOM_PK_NUMPAD_0, Key::Keypad0},
        {DOM_PK_NUMPAD_1, Key::Keypad1},
        {DOM_PK_NUMPAD_2, Key::Keypad2},
        {DOM_PK_NUMPAD_3, Key::Keypad3},
        {DOM_PK_NUMPAD_4, Key::Keypad4},
        {DOM_PK_NUMPAD_5, Key::Keypad5},
        {DOM_PK_NUMPAD_6, Key::Keypad6},
        {DOM_PK_NUMPAD_7, Key::Keypad7},
        {DOM_PK_NUMPAD_8, Key::Keypad8},
        {DOM_PK_NUMPAD_9, Key::Keypad9},
        {DOM_PK_NUMPAD_DECIMAL, Key::KeypadDecimal},
        {DOM_PK_NUMPAD_DIVIDE, Key::KeypadDivide},
        {DOM_PK_NUMPAD_MULTIPLY, Key::KeypadMultiply},
        {DOM_PK_NUMPAD_SUBTRACT, Key::KeypadSubtract},
        {DOM_PK_NUMPAD_ADD, Key::KeypadAdd},
        {DOM_PK_NUMPAD_ENTER, Key::KeypadEnter},
        {DOM_PK_NUMPAD_EQUAL, Key::KeypadEqual},

        {DOM_PK_SHIFT_LEFT, Key::LeftShift},
        {DOM_PK_CONTROL_LEFT, Key::LeftControl},
        {DOM_PK_ALT_LEFT, Key::LeftAlt},
        {DOM_PK_META_LEFT, Key::LeftSuper},
        {DOM_PK_SHIFT_RIGHT, Key::RightShift},
        {DOM_PK_CONTROL_RIGHT, Key::RightControl},
        {DOM_PK_ALT_RIGHT, Key::RightAlt},
        {DOM_PK_META_RIGHT, Key::RightSuper},
        {DOM_PK_CONTEXT_MENU, Key::Menu},
    };

    CanvasInputManager::CanvasInputManager()
    {
        emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_FALSE, this->_onKeyDown);
        emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_FALSE, this->_onKeyUp);
        emscripten_set_mousemove_callback("canvas", this, false, CanvasInputManager::_cursorPositionCallback);
    }

    CanvasInputManager::~CanvasInputManager()
    {
        emscripten_set_keydown_callback(
            EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_FALSE, nullptr);
        emscripten_set_keyup_callback(
            EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_FALSE, nullptr);
    }

    bool CanvasInputManager::IsDown(Key key)
    {
        return this->_held.find(key) != this->_held.end();
    }

    bool CanvasInputManager::IsPressed(Key key)
    {
        return this->_pressed.find(key) != this->_pressed.end();
    }

    bool CanvasInputManager::IsReleased(Key key)
    {
        return this->_released.find(key) != this->_released.end();
    }

    Math::Vec2 CanvasInputManager::MouseDelta()
    {
        return this->_cursorDelta;
    }

    void CanvasInputManager::Pump()
    {
        std::swap(this->_capturedPressed, this->_pressed);
        this->_capturedPressed.clear();
        std::swap(this->_capturedReleased, this->_released);
        this->_capturedReleased.clear();
        if (this->_framesSinceCameraMovement > 0)
        {
            this->_cursorDelta = {0, 0};
        }
        this->_framesSinceCameraMovement++;
    }

    bool CanvasInputManager::_onKeyDown(int eventType, const EmscriptenKeyboardEvent *event, void *userData)
    {
        auto *self = reinterpret_cast<CanvasInputManager *>(userData);

        DOM_PK_CODE_TYPE keycode = emscripten_compute_dom_pk_code(event->code);
        auto it = EmscriptenToEngineKey.find(keycode);
        Key engineKey = Key::Unknown;
        if (it != EmscriptenToEngineKey.end())
        {
            engineKey = it->second;
        }

        self->_held.insert(engineKey);
        self->_capturedPressed.insert(engineKey);

        return false;
    }

    bool CanvasInputManager::_onKeyUp(int eventType, const EmscriptenKeyboardEvent *event, void *userData)
    {
        auto *self = reinterpret_cast<CanvasInputManager *>(userData);

        DOM_PK_CODE_TYPE keycode = emscripten_compute_dom_pk_code(event->code);
        auto it = EmscriptenToEngineKey.find(keycode);
        Key engineKey = Key::Unknown;
        if (it != EmscriptenToEngineKey.end())
        {
            engineKey = it->second;
        }

        self->_held.erase(engineKey);
        self->_capturedReleased.insert(engineKey);

        return false;
    }

    bool CanvasInputManager::_cursorPositionCallback(int eventType, const EmscriptenMouseEvent *event, void *userData)
    {
        CanvasInputManager *self = static_cast<CanvasInputManager *>(userData);
        self->_cursorDelta.X = event->movementX;
        self->_cursorDelta.Y = event->movementY;
        self->_framesSinceCameraMovement = 0;
        return false;
    }
}
