// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include <algorithm>
#include <cstdio>

#include "choice_words.h"

static int failed = 0;
static void check(const char* what, const std::string& got, const std::string& want) {
    const bool ok = got == want;
    std::printf("%s %s\n", ok ? "ok" : "FAILED", what);
    if (!ok) {
        std::printf("  got  %s\n  want %s\n", got.c_str(), want.c_str());
        failed++;
    }
}

int main() {
    using launcher::choice_words;
    const std::string shader = "One of RetroArch's shaders. CRT Lottes and CRT Guest: flat, sharp. CRT Light: faint. For a slow computer. "
                               "Scanlines: the lines alone.";
    const std::vector<std::string> shaders = {"Off", "CRT Lottes", "CRT Guest", "CRT Light", "Scanlines: light", "xBRZ"};
    check("one with no words of its own", choice_words(shader, shaders, 0), "One of RetroArch's shaders.");
    check("two named together", choice_words(shader, shaders, 2), "One of RetroArch's shaders. CRT Lottes and CRT Guest: flat, sharp.");
    check("what follows a label is its", choice_words(shader, shaders, 3), "One of RetroArch's shaders. CRT Light: faint. For a slow computer.");
    check("a name that starts with the label", choice_words(shader, shaders, 4), "One of RetroArch's shaders. Scanlines: the lines alone.");
    const std::string screen = "Made for a monitor. Stood up: upright (e.g. a TV. Yes). As the cabinet (default): as it is.";
    check("brackets", choice_words(screen, {"Stood up", "As the cabinet (top to the left)"}, 0), "Made for a monitor. Stood up: upright (e.g. a TV. Yes).");
    check("a label in brackets", choice_words(screen, {"Stood up", "As the cabinet (top to the left)"}, 1), "Made for a monitor. As the cabinet (default): as it is.");
    const std::string whole = "Pieces: it isn't about one. On: it is.";
    check("one that goes through none is whole", choice_words(whole, {"Off", "On"}, 0), whole);
    check("nothing", choice_words("", {"Off", "On"}, 0), "");
    check("no full stop", choice_words("A thing. Off: no. On: yes", {"Off", "On"}, 1), "A thing. On: yes");
    return failed != 0;
}
