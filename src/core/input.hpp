#pragma once
#include <allegro5/allegro.h>
#include <array>
#include <bitset>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "core/platform.hpp"

namespace input {

enum class Device : uint8_t {
    KeyboardMouse = 0,
    Gamepad,
    PenTouch
};

enum class Action : uint8_t {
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

enum class Source : uint8_t {
    Key,
    MouseButton,
    JoyButton,
    JoyAxisNeg,
    JoyAxisPos
};

struct Binding {
    Action action;
    Source source;
    int16_t code = 0;       // ALLEGRO_KEY_*, mouse button (1..3), joy button, or joy axis
    uint8_t stick = 0;      // Joy stick index
    float deadzone = 0.25f;
};

struct Map {
    std::vector<Binding> bindings;

    void bind(Action action, Source src, int code, int stick = 0, float deadzone = 0.25f) {
        bindings.push_back({ action, src, static_cast<int16_t>(code), static_cast<uint8_t>(stick), deadzone });
    }

    void clear_action(Action action) {
        std::erase_if(bindings, [&](const Binding& b) { return b.action == action; });
    }

    void rebind_key(Action action, int allegro_keycode) {
        for (auto& b : bindings) {
            if (b.action == action && b.source == Source::Key) {
                b.code = static_cast<int16_t>(allegro_keycode);
                return;
            }
        }
        bind(action, Source::Key, allegro_keycode);
    }

    int primary_key(Action action) const {
        for (const auto& b : bindings) {
            if (b.action == action && b.source == Source::Key) return b.code;
        }
        return 0;
    }

    static Map make_default() {
        Map m;
        m.bindings.reserve(24);
        // Keyboard
        m.bind(Action::MoveLeft,        Source::Key, ALLEGRO_KEY_A);
        m.bind(Action::MoveLeft,        Source::Key, ALLEGRO_KEY_LEFT);
        m.bind(Action::MoveRight,       Source::Key, ALLEGRO_KEY_D);
        m.bind(Action::MoveRight,       Source::Key, ALLEGRO_KEY_RIGHT);
        m.bind(Action::MoveUp,          Source::Key, ALLEGRO_KEY_W);
        m.bind(Action::MoveUp,          Source::Key, ALLEGRO_KEY_UP);
        m.bind(Action::MoveDown,        Source::Key, ALLEGRO_KEY_S);
        m.bind(Action::MoveDown,        Source::Key, ALLEGRO_KEY_DOWN);
        m.bind(Action::Jump,            Source::Key, ALLEGRO_KEY_SPACE);
        m.bind(Action::ActionPrimary,   Source::Key, ALLEGRO_KEY_J);
        m.bind(Action::ActionPrimary,   Source::Key, ALLEGRO_KEY_ENTER);
        m.bind(Action::ActionSecondary, Source::Key, ALLEGRO_KEY_K);
        m.bind(Action::ActionSecondary, Source::Key, ALLEGRO_KEY_RSHIFT);
        m.bind(Action::Pause,           Source::Key, ALLEGRO_KEY_ESCAPE);

        // Gamepad & Siri Remote / MFi
        m.bind(Action::MoveLeft,        Source::JoyAxisNeg, 0, 0);
        m.bind(Action::MoveRight,       Source::JoyAxisPos, 0, 0);
        m.bind(Action::MoveUp,          Source::JoyAxisNeg, 1, 0);
        m.bind(Action::MoveDown,        Source::JoyAxisPos, 1, 0);
        m.bind(Action::Jump,            Source::JoyButton,  0);
        m.bind(Action::ActionPrimary,   Source::JoyButton,  1);
        m.bind(Action::ActionSecondary, Source::JoyButton,  2);
        m.bind(Action::Pause,           Source::JoyButton,  7);
        return m;
    }
};

struct State {
    Device active_device = Device::KeyboardMouse;
    bool auto_switch = true;

    // Bitmask action states (single-instruction checks)
    uint16_t down_mask = 0;
    uint16_t prev_mask = 0;
    std::array<float, static_cast<size_t>(Action::COUNT)> buffer_timers{};

    // Normalized 2D movement vector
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

    // Compact hardware caches (1 bit per key)
    std::bitset<ALLEGRO_KEY_MAX> keys{};
    uint8_t mouse_mask = 0;
    uint32_t joy_mask = 0;
    float joy_axes[4][4]{};

    // Multi-touch virtual stick & right-side zones
    int stick_touch_id = -1;
    float stick_origin_x = 0.0f, stick_origin_y = 0.0f;
    float touch_move_x = 0.0f, touch_move_y = 0.0f;
    bool touch_jump = false;
    bool touch_primary = false;

    static constexpr uint16_t bit(Action a) {
        return static_cast<uint16_t>(1u << static_cast<uint8_t>(a));
    }

    void begin_frame() {
        prev_mask = down_mask;
        pointer_clicked = false;
        last_captured_key = 0;
    }

    void process_event(const ALLEGRO_EVENT& ev, float view_w, float view_h) {
        switch (ev.type) {
            case ALLEGRO_EVENT_KEY_DOWN:
                if (ev.keyboard.keycode >= 0 && ev.keyboard.keycode < ALLEGRO_KEY_MAX) {
                    keys.set(static_cast<size_t>(ev.keyboard.keycode), true);
                }
                if (waiting_for_rebind) {
                    last_captured_key = ev.keyboard.keycode;
                    waiting_for_rebind = false;
                }
                if (auto_switch) active_device = Device::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_KEY_UP:
                if (ev.keyboard.keycode >= 0 && ev.keyboard.keycode < ALLEGRO_KEY_MAX) {
                    keys.set(static_cast<size_t>(ev.keyboard.keycode), false);
                }
                break;

            case ALLEGRO_EVENT_MOUSE_AXES:
                pointer_x = static_cast<float>(ev.mouse.x);
                pointer_y = static_cast<float>(ev.mouse.y);
                if (auto_switch) active_device = Device::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
                if (ev.mouse.button > 0 && ev.mouse.button <= 8) {
                    mouse_mask |= static_cast<uint8_t>(1u << (ev.mouse.button - 1));
                }
                pointer_x = static_cast<float>(ev.mouse.x);
                pointer_y = static_cast<float>(ev.mouse.y);
                pointer_down = true;
                pointer_clicked = true;
                if (auto_switch) active_device = Device::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_UP:
                if (ev.mouse.button > 0 && ev.mouse.button <= 8) {
                    mouse_mask &= static_cast<uint8_t>(~(1u << (ev.mouse.button - 1)));
                }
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
                    active_device = Device::Gamepad;
                }
                break;

            case ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN:
                if (ev.joystick.button >= 0 && ev.joystick.button < 32) {
                    joy_mask |= (1u << ev.joystick.button);
                }
                if (auto_switch) active_device = Device::Gamepad;
                break;

            case ALLEGRO_EVENT_JOYSTICK_BUTTON_UP:
                if (ev.joystick.button >= 0 && ev.joystick.button < 32) {
                    joy_mask &= ~(1u << ev.joystick.button);
                }
                break;

            case ALLEGRO_EVENT_TOUCH_BEGIN: {
                float tx = ev.touch.x, ty = ev.touch.y;
                pointer_x = tx; pointer_y = ty;
                pointer_down = true; pointer_clicked = true;
                if (auto_switch) active_device = Device::PenTouch;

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

    void evaluate(const Map& map, float dt = 1.0f / 60.0f) {
        uint16_t next_mask = 0;

        for (const auto& b : map.bindings) {
            bool active = false;
            switch (b.source) {
                case Source::Key:
                    active = (b.code >= 0 && b.code < ALLEGRO_KEY_MAX) && keys.test(static_cast<size_t>(b.code));
                    break;
                case Source::MouseButton:
                    active = (b.code > 0 && b.code <= 8) && ((mouse_mask & (1u << (b.code - 1))) != 0);
                    break;
                case Source::JoyButton:
                    active = (b.code >= 0 && b.code < 32) && ((joy_mask & (1u << b.code)) != 0);
                    break;
                case Source::JoyAxisNeg:
                    active = (b.stick < 4 && b.code < 4) && (joy_axes[b.stick][b.code] < -b.deadzone);
                    break;
                case Source::JoyAxisPos:
                    active = (b.stick < 4 && b.code < 4) && (joy_axes[b.stick][b.code] > b.deadzone);
                    break;
            }
            if (active) next_mask |= bit(b.action);
        }

        // Merge Multi-Touch Virtual Controls
        if (touch_jump)          next_mask |= bit(Action::Jump);
        if (touch_primary)       next_mask |= bit(Action::ActionPrimary);
        if (touch_move_x < -0.25f) next_mask |= bit(Action::MoveLeft);
        if (touch_move_x >  0.25f) next_mask |= bit(Action::MoveRight);
        if (touch_move_y < -0.25f) next_mask |= bit(Action::MoveUp);
        if (touch_move_y >  0.25f) next_mask |= bit(Action::MoveDown);

        down_mask = next_mask;

        // Update 120ms input buffer timers
        uint16_t newly_pressed = down_mask & ~prev_mask;
        for (size_t i = 0; i < static_cast<size_t>(Action::COUNT); ++i) {
            if (newly_pressed & (1u << i)) buffer_timers[i] = 0.12f;
            else buffer_timers[i] = std::max(0.0f, buffer_timers[i] - dt);
        }

        // Compute normalized movement vector
        float digital_x = (is_down(Action::MoveRight) ? 1.0f : 0.0f) - (is_down(Action::MoveLeft) ? 1.0f : 0.0f);
        float digital_y = (is_down(Action::MoveDown)  ? 1.0f : 0.0f) - (is_down(Action::MoveUp)   ? 1.0f : 0.0f);

        if (active_device == Device::PenTouch && stick_touch_id != -1) {
            move_x = touch_move_x;
            move_y = touch_move_y;
        } else if (active_device == Device::Gamepad && std::hypot(joy_axes[0][0], joy_axes[0][1]) > 0.25f) {
            move_x = joy_axes[0][0];
            move_y = joy_axes[0][1];
        } else {
            move_x = digital_x;
            move_y = digital_y;
        }
    }

    bool is_down(Action a) const     { return (down_mask & bit(a)) != 0; }
    bool is_pressed(Action a) const  { return ((down_mask & ~prev_mask) & bit(a)) != 0; }
    bool is_released(Action a) const { return ((~down_mask & prev_mask) & bit(a)) != 0; }

    // Consumes a buffered press within the last 120ms (great for responsive platformer jumps)
    bool consume_buffered(Action a) {
        size_t idx = static_cast<size_t>(a);
        if (buffer_timers[idx] > 0.0f) {
            buffer_timers[idx] = 0.0f;
            return true;
        }
        return false;
    }

    // Update input state from keymap
    void update(const Map& map) {
        evaluate(map, 1.0f / 60.0f);
    }

    // Process event and update pointer state
    void process_event(const ALLEGRO_EVENT& ev, float view_w, float view_h) {
        switch (ev.type) {
            case ALLEGRO_EVENT_KEY_DOWN:
                if (ev.keyboard.keycode >= 0 && ev.keyboard.keycode < ALLEGRO_KEY_MAX) {
                    keys.set(static_cast<size_t>(ev.keyboard.keycode), true);
                }
                if (waiting_for_rebind) {
                    last_captured_key = ev.keyboard.keycode;
                    waiting_for_rebind = false;
                }
                if (auto_switch) active_device = Device::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_KEY_UP:
                if (ev.keyboard.keycode >= 0 && ev.keyboard.keycode < ALLEGRO_KEY_MAX) {
                    keys.set(static_cast<size_t>(ev.keyboard.keycode), false);
                }
                break;

            case ALLEGRO_EVENT_MOUSE_AXES:
                pointer_x = static_cast<float>(ev.mouse.x);
                pointer_y = static_cast<float>(ev.mouse.y);
                if (auto_switch) active_device = Device::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
                if (ev.mouse.button > 0 && ev.mouse.button <= 8) {
                    mouse_mask |= static_cast<uint8_t>(1u << (ev.mouse.button - 1));
                }
                pointer_x = static_cast<float>(ev.mouse.x);
                pointer_y = static_cast<float>(ev.mouse.y);
                pointer_down = true;
                pointer_clicked = true;
                if (auto_switch) active_device = Device::KeyboardMouse;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_UP:
                if (ev.mouse.button > 0 && ev.mouse.button <= 8) {
                    mouse_mask &= static_cast<uint8_t>(~(1u << (ev.mouse.button - 1)));
                }
                pointer_down = false;
                pointer_clicked = false;
                break;

            case ALLEGRO_EVENT_JOYSTICK_CONFIGURATION:
                al_reconfigure_joysticks();
                break;

            case ALLEGRO_EVENT_JOYSTICK_AXIS:
                if (ev.joystick.stick < 4 && ev.joystick.axis < 4) {
                    joy_axes[ev.joystick.stick][ev.joystick.axis] = ev.joystick.pos;
                }
                if (auto_switch && std::abs(ev.joystick.pos) > 0.25f) {
                    active_device = Device::Gamepad;
                }
                break;

            case ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN:
                if (ev.joystick.button >= 0 && ev.joystick.button < 32) {
                    joy_mask |= (1u << ev.joystick.button);
                }
                if (auto_switch) active_device = Device::Gamepad;
                break;

            case ALLEGRO_EVENT_JOYSTICK_BUTTON_UP:
                if (ev.joystick.button >= 0 && ev.joystick.button < 32) {
                    joy_mask &= ~(1u << ev.joystick.button);
                }
                break;

            case ALLEGRO_EVENT_TOUCH_BEGIN: {
                float tx = ev.touch.x, ty = ev.touch.y;
                pointer_x = tx; pointer_y = ty;
                pointer_down = true; pointer_clicked = true;
                if (auto_switch) active_device = Device::PenTouch;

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
        evaluate(map);
    }

    // View dimensions
    float view_w = 0.0f;
    float view_h = 0.0f;

    // Update pointer state
    void update_pointer(float view_w, float view_h) {
        pointer_x = 0.0f;
        pointer_y = 0.0f;
        pointer_down = false;
        pointer_clicked = false;
        pointer_id = -1;
    }

    // Consume a click
    bool consume_click(uint32_t id) {
        if (pointer_id == id) {
            pointer_id = -1;
            pointer_clicked = true;
            return true;
        }
        return false;
    }

    // Get pointer ID
    uint32_t get_pointer_id() const {
        return pointer_id;
    }

    // Set pointer ID
    void set_pointer_id(uint32_t id) {
        pointer_id = id;
    }

    uint32_t pointer_id = -1;
};

} // namespace input

// Backward-compatible aliases so existing examples & panels compile without edits
using InputDevice   = input::Device;
using GameAction    = input::Action;
using BindingSource = input::Source;
using InputBinding  = input::Binding;
using InputMap      = input::Map;
using InputState    = input::State;
