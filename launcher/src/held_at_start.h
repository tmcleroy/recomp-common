// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A gamepad's buttons and sticks that were down already when the launcher first looked at it (an arcade stick with a switch
// stuck or a turbo lock on, a button still held from a game): not a press, until they are let go once.

#include <cstdint>
#include <map>

namespace launcher {

class HeldAtStart {
public:
    std::uint64_t first_look = 250;  // (ms: a driver may tell what is down a few frames after the gamepad is opened)

    // Whether `input` (0 to 63) of gamepad `pad`, `held` at `now` (ms), is the player's. To be asked each frame, held or not.
    bool plays(std::uint32_t pad, int input, bool held, std::uint64_t now) {
        Pad& one = pads_.try_emplace(pad, Pad{now, 0}).first->second;
        const std::uint64_t bit = std::uint64_t{1} << (input & 63);
        if (!held) {
            one.ignored &= ~bit;
            return false;
        }
        if (now - one.since <= first_look) {
            one.ignored |= bit;
        }
        return !(one.ignored & bit);
    }

    // Looked at anew (a game has just ended: what is still down is the game's)
    void forget() { pads_.clear(); }

private:
    struct Pad {
        std::uint64_t since, ignored;
    };
    std::map<std::uint32_t, Pad> pads_;  // (by SDL_JoystickID: one unplugged and back has a new one)
};

// The launcher's own. Its inputs: the SDL_GamepadButtons, and from kStick on each axis's two ways
inline HeldAtStart& held_at_start() {
    static HeldAtStart one;
    return one;
}
constexpr int kStick = 40;
constexpr int stick_input(int axis, bool up) { return kStick + axis * 2 + (up ? 1 : 0); }

}  // namespace launcher
