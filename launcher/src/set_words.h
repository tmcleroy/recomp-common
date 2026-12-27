// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// Why a game's ROM set can't be used, in words for the player: for a port's Description::check. Needs archive.h's library.

#include <filesystem>
#include <string>
#include <system_error>

#include "archive.h"

namespace launcher {

// `why`: what the game's own reading of the set at `path` said. An archive that can't be opened at all (a download cut short,
// another file under a zip's name) is said to be that, whatever `why` made of it; the folder the set is in is left out of the
// words, as the file's name is enough beside its game.
inline std::string refusal_words(const std::string& path, std::string why) {
    // (C++17's u8string is a string, C++20's its own type: both read here)
    const auto text = [](const auto& units) { return std::string(units.begin(), units.end()); };
    const std::filesystem::path file = std::filesystem::u8path(path);
    std::error_code error;
    if (std::filesystem::is_regular_file(file, error) && recomp::HasArchiveEnding(path) && !recomp::Archive().Open(path)) {
        return text(file.filename().u8string()) + " is damaged or not finished downloading: it doesn't open as a zip or 7z";
    }
    const std::filesystem::path folder = std::filesystem::is_directory(file, error) ? file : file.parent_path();
    const std::string in = text(folder.u8string()) + static_cast<char>(std::filesystem::path::preferred_separator), slashed = text(folder.generic_u8string()) + "/";
    for (const std::string& start : {in, slashed}) {
        for (size_t at; start.size() > 1 && (at = why.find(start)) != std::string::npos;) {
            why.erase(at, start.size());
        }
    }
    return why;
}

}  // namespace launcher
