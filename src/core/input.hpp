#pragma once
#include <allegro5/allegro.h>
#include <array>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "core/platform.hpp"

enum class InputDevice : uint8_t {
    KeyboardMouse = 0,
    Gamepad,
    PenTouch
};

enum class GameAction : uint8_t {
    MoveLeft = 0,
    MoveRight,
    MoveUp,
    MoveDown,
    Jump,
    ActionPrimary,
    ActionSecondary,
    Pause,
    COUNT
};

enum class BindingSource : uint8_t {
    Key,
    MouseButton,
    JoyButton,
    JoyAxisNeg,
    JoyAxisPos
};

struct InputBinding {
    GameAction action;
    BindingSource source;
    int code = 0;       // ALLEGRO_KEY_*, mouse button (1..3), joy button, or joy axis index
    int stick = 0;      // For JoyAxis*
    float deadzone = 0.25f;
};

struct InputMap {
    std::vector<InputBinding> bindings;

    void bind(GameAction action, BindingSource src, int code, int stick = 0) {
        bindings.push_back({ action, src, code, stick, 0.25f });
    }

    void clear_action(GameAction action) {
        std::erase_if(bindings, [&](const InputBinding& b) { return b.action == action; });
    }

    // Rebind the primary key for an action (used by Settings Panel key-remapper)
    void rebind_key(GameAction action, int allegro_keycode) {
        for (auto& b : bindings) {
            if (b.action == action && b.source == BindingSource::Key) {
                b.code = allegro_keycode;
                return;
            }
        }
        bind(action, BindingSource::Key, allegro_keycode);
    }

    int primary_key(GameAction action) const {
        for (const auto& b : bindings) {
            if (b.action == action && b.source == BindingSource::Key) return b.code;
        }
        return 0;
    }

    static InputMap make_default() {
        InputMap m;
        // Keyboard (WASD + Arrows + J/K/Space/Esc)
        m.bind(GameAction::MoveLeft,        BindingSource::Key, ALLEGRO_KEY_A);
        m.bind(GameAction::MoveLeft,        BindingSource::Key, ALLEGRO_KEY_LEFT);
        m.bind(GameAction::MoveRight,       BindingSource::Key, ALLEGRO_KEY_D);
        m.bind(GameAction::MoveRight,       BindingSource::Key, ALLEGRO_KEY_RIGHT);
        m.bind(GameAction::MoveUp,          BindingSource::Key, ALLEGRO_KEY_W);
        m.bind(GameAction::MoveUp,          BindingSource::Key, ALLEGRO_KEY_UP);
        m.bind(GameAction::MoveDown,        BindingSource::Key, ALLEGRO_KEY_S);
        m.bind(GameAction::MoveDown,        BindingSource::Key, ALLEGRO_KEY_DOWN);
        m.bind(GameAction::Jump,            BindingSource::Key, ALLEGRO_KEY_SPACE);
        m.bind(GameAction::ActionPrimary,   BindingSource::Key, ALLEGRO_KEY_J);
        m.bind(GameAction::ActionPrimary,   BindingSource::Key, ALLEGRO_KEY_ENTER);
        m.bind(GameAction::ActionSecondary, BindingSource::Key, ALLEGRO_KEY_K);
        m.bind(GameAction::ActionSecondary, BindingSource::Key, ALLEGRO_KEY_RSHIFT);
        m.bind(GameAction::Pause,           BindingSource::Key, ALLEGRO_KEY_ESCAPE);

        // Standard Gamepad & Apple Siri Remote / MFi Controller
        m.bind(GameAction::MoveLeft,        BindingSource::JoyAxisNeg, 0, 0);
        m.bind(GameAction::MoveRight,       BindingSource::JoyAxisPos, 0, 0);
        m.bind(GameAction::MoveUp,          BindingSource::JoyAxisNeg, 1, 0);
        m.bind(GameAction::MoveDown,        BindingSource::JoyAxisPos, 1, 0);
        m.bind(GameAction::Jump,            BindingSource::JoyButton,  0); // A / Cross / Siri Select
        m.bind(GameAction::ActionPrimary,   BindingSource::JoyButton,  1); // B / Circle
        m.bind(GameAction::ActionSecondary, BindingSource::JoyButton,  2); // X / Square
        m.bind(GameAction::Pause,           BindingSource::JoyButton,  7); // Start / Menu
        return m;
    }
};

struct InputState {
    InputDevice active_device = InputDevice::KeyboardMouse;
    bool auto_switch = true;

    std::array<bool, static_cast<size_t>(GameAction::COUNT)> down{};
    std::array<bool, static_cast<size_t>(GameAction::COUNT)> prev_down{};

    float move_x = 0.0f;
    float move_y = 0.0f;

    // Unified Pointer (Mouse + Primary Touch)
    float pointer_x = 0.0f;
    float pointer_y = 0.0f;
    bool pointer_down = false;
    bool pointer_clicked = false;

    // Key-remapping capture
    bool waiting_for_rebind = false;
    int last_captured_key = 0;

    // Raw hardware state caches (updated from events, evaluated via InputMap)
    std::array<bool, ALLEGRO_KEY_MAX> keys{};
    std::array<bool, 8> mouse_buttons{};
    std::array<bool, 32> joy_buttons{};
    float joy_axes[4][4]{};

    // Multi-touch virtual stick state (left half of screen = move stick, right half = action/jump)
    int stick_touch_id = -1;
    float stick_origin_x = 0.0f, stick_origin_y = 0.0f;
    float touch_move_x = 0.0f, touch_move_y = 0.0f;
    bool touch_jump = false;
    bool touch_primary = false;

    void begin_frame() {
        prev_down = down;
        pointer_clicked = false;
        last_captured_key = 0;
    }

    void process_event(const ALLEGRO_EVENT& ev, float view_w, float view_h) {
        switch (ev.type) {
            case ALLEGRO_EVENT_KEY_DOWN:
                if (ev.keyboard.keycode < ALLEGRO_KEY_MAX) keys[ev.keyboard.keycode] = true;
                if (waiting_for_rebind) {
                    last_captured_key = ev.keyboard.keycode;
                    waiting_for_rebind = false;
                }
                if (auto_switch) active_device = InputDevice::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_KEY_UP:
                if (ev.keyboard.keycode < ALLEGRO_KEY_MAX) keys[ev.keyboard.keycode] = false;
                break;

            case ALLEGRO_EVENT_MOUSE_AXES:
                pointer_x = static_cast<float>(ev.mouse.x);
                pointer_y = static_cast<float>(ev.mouse.y);
                if (auto_switch) active_device = InputDevice::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
                if (ev.mouse.button < 8) mouse_buttons[ev.mouse.button] = true;
                pointer_x = static_cast<float>(ev.mouse.x);
                pointer_y = static_cast<float>(ev.mouse.y);
                pointer_down = true;
                pointer_clicked = true;
                if (auto_switch) active_device = InputDevice::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_UP:
                if (ev.mouse.button < 8) mouse_buttons[ev.mouse.button] = false;
                pointer_down = false;
                break;

            case ALLEGRO_EVENT_JOYSTICK_CONFIGURATION:
                al_reconfigure_joysticks();
                break;

            case ALLEGRO_EVENT_JOYSTICK_AXIS:
                if (ev.joystick.stick < 4 && ev.joystick.axis < 4) {
                    joy_axes[ev.joystick.stick][ev.joystick.axis] = ev.joystick.pos;
                }
                if (auto_switch && std::abs(ev.joystick.pos) > 0.25f) {
                    active_device = InputDevice::Gamepad;
                }
                break;

            case ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN:
                if (ev.joystick.button < 32) joy_buttons[ev.joystick.button] = true;
                if (auto_switch) active_device = InputDevice::Gamepad;
                break;

            case ALLEGRO_EVENT_JOYSTICK_BUTTON_UP:
                if (ev.joystick.button < 32) joy_buttons[ev.joystick.button] = false;
                break;

            case ALLEGRO_EVENT_TOUCH_BEGIN: {
                float tx = ev.touch.x, ty = ev.touch.y;
                pointer_x = tx; pointer_y = ty;
                pointer_down = true; pointer_clicked = true;
                if (auto_switch) active_device = InputDevice::PenTouch;

                if (tx < view_w * 0.45f && stick_touch_id == -1) {
                    stick_touch_id = ev.touch.id;
                    stick_origin_x = tx;
                    stick_origin_y = ty;
                } else if (ty < view_h * 0.55f) {
                    touch_jump = true;
                } else {
                    touch_primary = true;
                }
                break;
            }

            case ALLEGRO_EVENT_TOUCH_MOVE: {
                float tx = ev.touch.x, ty = ev.touch.y;
                if (ev.touch.id == stick_touch_id) {
                    constexpr float max_r = 56.0f;
                    touch_move_x = std::clamp((tx - stick_origin_x) / max_r, -1.0f, 1.0f);
                    touch_move_y = std::clamp((ty - stick_origin_y) / max_r, -1.0f, 1.0f);
                } else {
                    pointer_x = tx;
                    pointer_y = ty;
                }
                break;
            }

            case ALLEGRO_EVENT_TOUCH_END:
            case ALLEGRO_EVENT_TOUCH_CANCEL:
                if (ev.touch.id == stick_touch_id) {
                    stick_touch_id = -1;
                    touch_move_x = 0.0f;
                    touch_move_y = 0.0f;
                } else {
                    pointer_down = false;
                    touch_jump = false;
                    touch_primary = false;
                }
                break;
        }
    }

    void evaluate(const InputMap& map) {
        down.fill(false);

        for (const auto& b : map.bindings) {
            bool active = false;
            switch (b.source) {
                case BindingSource::Key:
                    active = (b.code >= 0 && b.code < ALLEGRO_KEY_MAX) && keys[b.code];
                    break;
                case BindingSource::MouseButton:
                    active = (b.code >= 0 && b.code < 8) && mouse_buttons[b.code];
                    break;
                case BindingSource::JoyButton:
                    active = (b.code >= 0 && b.code < 32) && joy_buttons[b.code];
                    break;
                case BindingSource::JoyAxisNeg:
                    active = (b.stick < 4 && b.code < 4) && (joy_axes[b.stick][b.code] < -b.deadzone);
                    break;
                case BindingSource::JoyAxisPos:
                    active = (b.stick < 4 && b.code < 4) && (joy_axes[b.stick][b.code] > b.deadzone);
                    break;
            }
            if (active) down[static_cast<size_t>(b.action)] = true;
        }

        // Merge Multi-Touch Virtual Controls
        if (touch_jump)          down[size_t(GameAction::Jump)] = true;
        if (touch_primary)       down[size_t(GameAction::ActionPrimary)] = true;
        if (touch_move_x < -0.25f) down[size_t(GameAction::MoveLeft)] = true;
        if (touch_move_x >  0.25f) down[size_t(GameAction::MoveRight)] = true;
        if (touch_move_y < -0.25f) down[size_t(GameAction::MoveUp)] = true;
        if (touch_move_y >  0.25f) down[size_t(GameAction::MoveDown)] = true;

        // Compute normalized movement vector
        float digital_x = (is_down(GameAction::MoveRight) ? 1.0f : 0.0f) - (is_down(GameAction::MoveLeft) ? 1.0f : 0.0f);
        float digital_y = (is_down(GameAction::MoveDown)  ? 1.0f : 0.0f) - (is_down(GameAction::MoveUp)   ? 1.0f : 0.0f);

        if (active_device == InputDevice::PenTouch && stick_touch_id != -1) {
            move_x = touch_move_x;
            move_y = touch_move_y;
        } else if (active_device == InputDevice::Gamepad && std::hypot(joy_axes[0][0], joy_axes[0][1]) > 0.25f) {
            move_x = joy_axes[0][0];
            move_y = joy_axes[0][1];
        } else {
            move_x = digital_x;
            move_y = digital_y;
        }
    }

    bool is_down(GameAction a) const    { return down[static_cast<size_t>(a)]; }
    bool is_pressed(GameAction a) const { return down[size_t(a)] && !prev_down[size_t(a)]; }
};
