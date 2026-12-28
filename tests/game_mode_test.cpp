// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// Game Mode told from a desktop, the drives a player put in, and addresses as they are said (launcher/src/game_mode.h)
#include "../launcher/src/game_mode.h"

#include <cstdio>

static int g_bad = 0;
#define CHECK(what) ((what) ? (void)0 : (void)(g_bad++, std::printf("FAILED: line %d: %s\n", __LINE__, #what)))

int main() {
    using namespace launcher;
    CHECK(game_mode_in(nullptr, "gamescope", nullptr, nullptr));
    CHECK(game_mode_in(nullptr, nullptr, "2973621326", "gamescope-0"));
    CHECK(!game_mode_in(nullptr, "KDE", "2973621326", nullptr));  // (Steam on the desktop)
    CHECK(!game_mode_in(nullptr, "KDE", nullptr, "gamescope-0") && !game_mode_in(nullptr, nullptr, nullptr, nullptr));
    CHECK(game_mode_in("1", "KDE", nullptr, nullptr) && !game_mode_in("0", "gamescope", nullptr, nullptr));

    const std::vector<Place> found = drives_in(
        "/dev/nvme0n1p8 /home ext4 rw 0 0\n/dev/mmcblk0p1 /run/media/mmcblk0p1 ext4 rw 0 0\n"
        "/dev/sda1 /run/media/deck/My\\040Games exfat rw 0 0\ntmpfs /run/user/1000 tmpfs rw 0 0\n\n");
    CHECK(found.size() == 2);
    CHECK(found.size() == 2 && found[0].name == "SD card" && found[0].folder == "/run/media/mmcblk0p1");
    CHECK(found.size() == 2 && found[1].name == "My Games" && found[1].folder == "/run/media/deck/My Games");

    CHECK(shown_address("file:///games/My%20Games/%C3%A9") == "/games/My Games/\xC3\xA9");
    CHECK(shown_address("https://example.org/issues/new?title=a%20b") == "https://example.org/issues/new");
    std::printf(g_bad ? "game_mode_test: %d wrong\n" : "game_mode_test: all as it should be\n", g_bad);
    return g_bad != 0;
}
