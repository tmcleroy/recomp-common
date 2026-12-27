// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A file moved to its place (over what is there, as std::filesystem::rename). On Windows another program may have it open for
// a moment, a virus scanner reading what was just written, and the move is refused: it is tried again, for up to two seconds.

#include <chrono>
#include <filesystem>
#include <system_error>
#include <thread>

namespace launcher {

constexpr int kMoveTries = 40, kMoveWait = 50;  // (and milliseconds between two)

// Whether waiting may help: not when the file is not there, or the place is on another drive
inline bool move_may_work_later(const std::error_code& error) {
    return error && error != std::errc::no_such_file_or_directory && error != std::errc::cross_device_link && error != std::errc::no_space_on_device;
}

// `move(error)` until it works, can't, or has been tried `tries` times; `wait()` between
template <typename Move, typename Wait>
void try_moving(Move move, Wait wait, int tries, std::error_code& error) {
    for (int n = 0;; n++) {
        error.clear();
        move(error);
        if (!move_may_work_later(error) || n + 1 >= tries) {
            return;
        }
        wait();
    }
}

inline void put_in_place(const std::filesystem::path& from, const std::filesystem::path& to, std::error_code& error) {
#ifdef _WIN32
    constexpr int tries = kMoveTries;
#else
    constexpr int tries = 1;
#endif
    try_moving([&](std::error_code& e) { std::filesystem::rename(from, to, e); },
               [] { std::this_thread::sleep_for(std::chrono::milliseconds(kMoveWait)); }, tries, error);
}

}  // namespace launcher
