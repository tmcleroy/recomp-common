// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A game's message to its player, outside its picture: why it can't start, or how an online match ended. The system's box, but in
// SteamOS's Game Mode, where a gamepad can't close that one: there the launcher names a file (RECOMP_MESSAGE_FILE), the game
// leaves its words in it, and the launcher shows them on a screen of its own once the game has ended (launcher/src/game_mode.h).
// So: for a message after which the game ends.

#include <SDL3/SDL.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace recomp {

// Left for the launcher: false when it asked for none, or it can't be written
inline bool LeaveMessage(const std::string& text) {
    const char* file = std::getenv("RECOMP_MESSAGE_FILE");
    if (!file || !*file) {
        return false;
    }
    std::ofstream out(std::filesystem::path(file), std::ios::binary | std::ios::trunc);
    out << text;
    out.close();
    return !out.fail();
}

inline void ShowMessage(SDL_MessageBoxFlags kind, const std::string& title, const std::string& text, SDL_Window* window = nullptr) {
    if (!LeaveMessage(text)) {
        SDL_ShowSimpleMessageBox(kind, title.c_str(), text.c_str(), window);
    }
}

}  // namespace recomp
