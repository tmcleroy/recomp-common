// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// SteamOS's Game Mode (gamescope as the desktop): one window at a time fills the screen, so a file dialog, a file manager or
// a browser that opens over the launcher can't be left with a gamepad. There files are chosen in the launcher's own browser
// (App::browser), and what would open outside is said instead, with its path or address.

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

namespace launcher {

// By the environment: the desktop is gamescope, or a game of Steam's inside one (RECOMP_GAME_MODE=1 or 0: said for a test)
inline bool game_mode_in(const char* said, const char* desktop, const char* steam_game, const char* gamescope) {
    if (said && *said) {
        return *said != '0';
    }
    return (desktop && std::strstr(desktop, "gamescope")) || (steam_game && *steam_game && gamescope && *gamescope);
}
inline bool game_mode() {
#ifdef __ANDROID__
    return false;
#else
    static const bool on = game_mode_in(std::getenv("RECOMP_GAME_MODE"), std::getenv("XDG_CURRENT_DESKTOP"), std::getenv("SteamGameId"),
                                        std::getenv("GAMESCOPE_WAYLAND_DISPLAY"));
    return on;
#endif
}

// A message in Game Mode, in place of the system's box, which a gamepad can't close there: a screen of the launcher's own, closed
// with a gamepad, a key or the mouse. The button pressed (0: the first); Back is the last. -1: no window could be made (main.cpp)
int message_screen(const std::string& title, const std::string& text, const std::vector<std::string>& buttons);

// The words a game left for its player (message_box.h): the file they are in, and what it says ("": nothing; it is then gone)
inline std::filesystem::path message_file(const std::filesystem::path& folder) {
    return folder / "message.txt";
}
std::string take_message(const std::filesystem::path& folder);

// Where the browser starts from: a name and a folder
struct Place {
    std::string name;
    std::filesystem::path folder;
};

// The drives and cards in Linux's list of what is mounted (/proc/mounts), those a player put in: under /run/media, /media or /mnt
inline std::vector<Place> drives_in(const std::string& mounts) {
    std::vector<Place> drives;
    std::istringstream lines(mounts);
    for (std::string line; std::getline(lines, line);) {
        std::istringstream words(line);
        std::string device, at;
        words >> device >> at;
        std::string folder;
        for (size_t i = 0; i < at.size(); i++) {  // (a space in it is \040)
            if (at[i] == '\\' && i + 3 < at.size()) {
                folder += static_cast<char>(std::strtol(at.substr(i + 1, 3).c_str(), nullptr, 8));
                i += 3;
            } else {
                folder += at[i];
            }
        }
        if (folder.rfind("/run/media/", 0) != 0 && folder.rfind("/media/", 0) != 0 && folder.rfind("/mnt/", 0) != 0) {
            continue;
        }
        const std::filesystem::path path = std::filesystem::u8path(folder);
        drives.push_back({device.rfind("/dev/mmcblk", 0) == 0 ? "SD card" : path.filename().u8string(), path});
    }
    return drives;
}
// Those of this computer
std::vector<Place> drives();

// An address as a player reads it: a file's as its path, a web page's without what follows its "?"
inline std::string shown_address(const std::string& url) {
    if (url.rfind("file://", 0) != 0) {
        return url.substr(0, url.find('?'));
    }
    std::string path;
    for (size_t i = 7; i < url.size(); i++) {
        if (url[i] == '%' && i + 2 < url.size() && std::isxdigit(static_cast<unsigned char>(url[i + 1])) && std::isxdigit(static_cast<unsigned char>(url[i + 2]))) {
            path += static_cast<char>(std::stoi(url.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else {
            path += url[i];
        }
    }
    return path;
}

// Opens a folder, a file or a web page with the system's program for it (SDL_OpenURL). In Game Mode: says where it is instead
bool open_outside(const std::string& url);
// ... which this draws, each frame, where the browser is drawn. `back`: the gamepad's button that closes it
void outside_popup(int back);

}  // namespace launcher
