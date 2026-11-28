// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// Controllers SDL has no mapping for (gamepads.h, MapUnknownJoystick): a virtual joystick with no gamepad layout,
// as an arcade stick in DirectInput mode is, becomes a gamepad with the generic DirectInput layout; one with too few
// inputs stays a joystick.
#include "gamepads.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>

#define CHECK(what)                                                                     \
    do {                                                                                \
        if (!(what)) {                                                                  \
            fprintf(stderr, "%s:%d: not so: %s\n", __FILE__, __LINE__, #what);         \
            exit(1);                                                                    \
        }                                                                               \
    } while (0)

static SDL_JoystickID Attach(const char *name, int buttons, int axes, int hats) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_UNKNOWN;
    desc.vendor_id = 0x1234;
    desc.product_id = static_cast<Uint16>(0x5600 + buttons);
    desc.naxes = static_cast<Uint16>(axes);
    desc.nbuttons = static_cast<Uint16>(buttons);
    desc.nhats = static_cast<Uint16>(hats);
    desc.name = name;
    return SDL_AttachVirtualJoystick(&desc);
}

int main() {
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    CHECK(SDL_Init(SDL_INIT_GAMEPAD));
    const SDL_JoystickID stick = Attach("Arcade, Stick", 10, 2, 1);
    const SDL_JoystickID knob = Attach("Knob", 2, 1, 0);
    CHECK(stick && knob);
    const bool before = SDL_IsGamepad(stick);
    if (before) {
        printf("gamepads_test: skipped (this SDL maps virtual joysticks itself)\n");
        return 0;
    }
    CHECK(recomp::MapUnknownJoysticks() == 1);
    CHECK(SDL_IsGamepad(stick) && !SDL_IsGamepad(knob));
    CHECK(!recomp::MapUnknownJoystick(stick)); // (once only)
    SDL_Gamepad *pad = SDL_OpenGamepad(stick);
    SDL_Joystick *joy = SDL_GetGamepadJoystick(pad);
    CHECK(pad && joy);
    // (b1 is Cross, the south button; b9 Start; the hat's down the d-pad's)
    SDL_SetJoystickVirtualButton(joy, 1, true);
    SDL_SetJoystickVirtualButton(joy, 9, true);
    SDL_SetJoystickVirtualHat(joy, 0, SDL_HAT_DOWN);
    SDL_UpdateJoysticks();
    CHECK(SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH));
    CHECK(SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START));
    CHECK(SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN));
    CHECK(!SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST));
    SDL_CloseGamepad(pad);
    SDL_Quit();
    printf("gamepads_test: ok\n");
    return 0;
}
