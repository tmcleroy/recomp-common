// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "../launcher/src/held_at_start.h"
#include "../launcher/src/put_in_place.h"

#undef NDEBUG
#include <cassert>
#include <fstream>
#include <iostream>

int main() {
    launcher::HeldAtStart h;
    assert(!h.plays(1, 9, true, 1000));   // (down at the first look)
    assert(!h.plays(1, 0, false, 1000));
    assert(!h.plays(1, 3, true, 1100));   // (told of a few frames later)
    assert(!h.plays(1, 9, true, 3600000));
    assert(h.plays(1, 0, true, 5000));    // (another button, meanwhile)
    assert(!h.plays(1, 9, false, 3600001));
    assert(h.plays(1, 9, true, 3600002));
    assert(!h.plays(2, 0, true, 3700000));  // (a second gamepad's own)
    assert(h.plays(1, 0, true, 3700000));
    assert(!h.plays(1, launcher::stick_input(5, true), false, 3700000));
    static_assert(launcher::stick_input(5, true) < 64);
    assert(h.plays(1, 0, true, 3800000));
    h.forget();
    assert(!h.plays(1, 0, true, 3800001));  // (held as a game ended, on a gamepad seen long before)
    assert(!h.plays(1, 0, false, 3800400));
    assert(h.plays(1, 0, true, 3800401));
    std::cout << "ok: a button held since before the launcher\n";

    // A file moved to its place: tried again while another program has it, not for ever, nor when it can't help
    std::error_code error;
    int moves = 0, waits = 0;
    const auto wait = [&] { waits++; };
    launcher::try_moving([&](std::error_code& e) { if (++moves < 4) e = std::make_error_code(std::errc::permission_denied); }, wait, 40, error);
    assert(!error && moves == 4 && waits == 3);
    moves = waits = 0;
    launcher::try_moving([&](std::error_code& e) { moves++; e = std::make_error_code(std::errc::permission_denied); }, wait, 40, error);
    assert(error && moves == 40 && waits == 39);
    moves = 0;
    launcher::try_moving([&](std::error_code& e) { moves++; e = std::make_error_code(std::errc::no_such_file_or_directory); }, wait, 40, error);
    assert(error && moves == 1);
    const auto dir = std::filesystem::temp_directory_path() / "put_in_place_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    std::ofstream(dir / "a") << "new";
    std::ofstream(dir / "b") << "old one";
    launcher::put_in_place(dir / "a", dir / "b", error);
    assert(!error && std::filesystem::file_size(dir / "b") == 3 && !std::filesystem::exists(dir / "a"));
    std::filesystem::remove_all(dir);
    std::cout << "ok: a file moved to its place\n";
}
