#pragma once
#include <allegro5/allegro.h>
#include <cstdint>

enum class PlatformKind : uint8_t {
    Desktop, // Windows, macOS, Linux
    Web,     // Emscripten WASM
    Mobile,  // iOS
    Tv       // tvOS
};

struct PlatformCaps {
    PlatformKind kind = PlatformKind::Desktop;
    bool has_keyboard = false;
    bool has_mouse    = false;
    bool has_gamepad  = false;
    bool has_touch    = false;
    bool is_fullscreen_only = false;

    static PlatformCaps detect_and_install() {
        PlatformCaps caps{};

#if defined(__EMSCRIPTEN__)
        caps.kind = PlatformKind::Web;
#elif defined(ALLEGRO_TVOS)
        caps.kind = PlatformKind::Tv;
        caps.is_fullscreen_only = true;
#elif defined(ALLEGRO_IPHONE)
        caps.kind = PlatformKind::Mobile;
        caps.is_fullscreen_only = true;
#else
        caps.kind = PlatformKind::Desktop;
#endif

        // Probe hardware dynamically instead of scattering #ifdefs in app logic
        if (caps.kind != PlatformKind::Tv && caps.kind != PlatformKind::Mobile) {
            caps.has_keyboard = al_install_keyboard();
            caps.has_mouse    = al_install_mouse();
        } else {
            // External Bluetooth keyboards on iOS/tvOS still work if installed
            caps.has_keyboard = al_install_keyboard();
            caps.has_mouse    = false;
        }

        caps.has_gamepad = al_install_joystick();
        caps.has_touch   = al_install_touch_input();
        return caps;
    }

    void register_event_sources(ALLEGRO_EVENT_QUEUE* queue) const {
        if (has_keyboard && al_is_keyboard_installed()) {
            al_register_event_source(queue, al_get_keyboard_event_source());
        }
        if (has_mouse && al_is_mouse_installed()) {
            al_register_event_source(queue, al_get_mouse_event_source());
        }
        if (has_gamepad && al_is_joystick_installed()) {
            al_register_event_source(queue, al_get_joystick_event_source());
        }
        if (has_touch && al_is_touch_input_installed()) {
            al_register_event_source(queue, al_get_touch_input_event_source());
        }
    }
};
