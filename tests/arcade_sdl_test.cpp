// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// The arcade monitor's choice of mode (arcade_sdl.h), on made-up lists of modes: no screen needed.
#include "../src/arcade_screen.h"
#include "../src/crt_picture.h"

#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace recomp::sdl;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                                    \
            exit(1);                                                                                                   \
        }                                                                                                              \
    } while (0)

namespace {
    SDL_DisplayMode Mode(int w, int h, float rate, float density = 1.0f) {
        SDL_DisplayMode mode{};
        mode.w = w;
        mode.h = h;
        mode.refresh_rate = rate;
        mode.pixel_density = density;
        return mode;
    }
    int Pick(std::vector<SDL_DisplayMode> modes, ArcadeMode want, const ArcadeBoard &board) {
        std::vector<const SDL_DisplayMode *> list;
        for (const SDL_DisplayMode &mode : modes) {
            list.push_back(&mode);
        }
        return ArcadeModeIndex(list.data(), static_cast<int>(list.size()), want, board);
    }
} // namespace

int main() {
    const ArcadeBoard cps2{384, 224, 59.64}, naomi{640, 480, 59.94}, cave{320, 240, 57.55};
    // (the board's own: exactly its size, the refresh nearest; never another size, nor a rate 5 Hz off)
    CHECK(Pick({Mode(1920, 1080, 60), Mode(384, 224, 60), Mode(384, 224, 59.6f)}, ArcadeMode::Board, cps2) == 2);
    CHECK(Pick({Mode(384, 240, 59.64f), Mode(400, 224, 59.64f), Mode(384, 224, 50)}, ArcadeMode::Board, cps2) == -1);
    CHECK(Pick({Mode(192, 112, 59.6f, 2.0f)}, ArcadeMode::Board, cps2) == 0); // (points times density)
    CHECK(Pick({Mode(384, 224, 59.6f)}, ArcadeMode::Off, cps2) == -1);
    // (super: 1920 columns or more of its lines, the widest at the nearest refresh)
    CHECK(Pick({Mode(1280, 224, 59.6f), Mode(1920, 224, 59.6f), Mode(2560, 224, 59.6f), Mode(3840, 224, 50)}, ArcadeMode::Super, cps2) == 2);
    CHECK(Pick({Mode(2560, 224, 61), Mode(1920, 224, 59.64f)}, ArcadeMode::Super, cps2) == 1);
    // (224 before 240, wherever 240 comes in the list; 240 where there is no 224)
    CHECK(Pick({Mode(2560, 240, 59.64f), Mode(2560, 224, 60)}, ArcadeMode::Super, cps2) == 1);
    CHECK(Pick({Mode(2560, 224, 60), Mode(2560, 240, 59.64f)}, ArcadeMode::Super, cps2) == 0);
    CHECK(Pick({Mode(640, 480, 60), Mode(2560, 240, 59.9f)}, ArcadeMode::Super, cps2) == 1);
    // (a board of 240 lines or more: its own lines alone)
    CHECK(Pick({Mode(2560, 240, 57.5f)}, ArcadeMode::Super, cave) == 0);
    CHECK(Pick({Mode(2560, 224, 57.5f)}, ArcadeMode::Super, cave) == -1);
    CHECK(Pick({Mode(320, 240, 57.55f), Mode(320, 240, 60)}, ArcadeMode::Board, cave) == 0);
    CHECK(Pick({Mode(2560, 240, 59.94f), Mode(2560, 480, 59.94f)}, ArcadeMode::Super, naomi) == 1);
    CHECK(Pick({Mode(640, 480, 59.94f)}, ArcadeMode::Board, naomi) == 0);
    // (the picture on 240 lines: its 224 one for one in the middle; on its own lines, or the desktop's, as it was)
    const SDL_FRect fill{0, 0, 2560, 240};
    const SDL_FRect mid = ArcadeLines(fill, 240, 224);
    CHECK(mid.y == 8 && mid.h == 224 && mid.w == 2560);
    const SDL_FRect same = ArcadeLines({0, 0, 2560, 224}, 224, 224);
    CHECK(same.y == 0 && same.h == 224);
    CHECK(ArcadeLines({0, 0, 1920, 1080}, 1080, 224).h == 1080);
    // (the CRT found by its desktop: the fewest lines of 576 or fewer; none such, -1 (the main one))
    const int lcdTv[] = {1080, 480};
    CHECK(LowestScreenIndex(lcdTv, 2) == 1);
    const int tvFirst[] = {224, 1080, 480};
    CHECK(LowestScreenIndex(tvFirst, 3) == 0);
    const int lcds[] = {1080, 1440, 0};
    CHECK(LowestScreenIndex(lcds, 3) == -1);
    CHECK(CrtScreen(0, 1) == kAutoScreen && CrtScreen(0, 0) == 0 && CrtScreen(2, 1) == 1 && CrtScreen(9, 2) == 3);
    CHECK(CrtMode(0) == ArcadeMode::Off && CrtMode(1) == ArcadeMode::Super && CrtMode(2) == ArcadeMode::Super);
    CHECK(std::string(kMonitorPresets[CrtMonitorPreset(1)]) == "generic_15" && std::string(kMonitorPresets[CrtMonitorPreset(2)]) == "arcade_15");
    CHECK(CrtOutputDescription(cps2).find("59.640 Hz") != std::string::npos && CrtOutputDescription(cps2).find("224 lines") != std::string::npos);
    // (a board that sends its picture interlaced, an Xbox's 480i, says so; the others never)
    const ArcadeBoard xbox{640, 480, 59.94, true};
    CHECK(CrtOutputDescription(xbox).find("480 lines, interlaced, and 59.940 Hz") != std::string::npos);
    CHECK(CrtOutputDescription(cps2).find("interlaced") == std::string::npos && !naomi.interlaced);
    // (the CRT picture's adjusting: steps clamped, the mode made once the presses stop, Reset, Keep and Cancel)
    {
        CrtPictureAdjust adjust;
        adjust.Start({1, 2, 3});
        CHECK(adjust.IsOpen());
        CrtGeometry due;
        CHECK(!adjust.Due(1000, due));
        adjust.Press(CrtAction::Right, 1000);
        adjust.Press(CrtAction::Down, 2000);
        CHECK(adjust.Now() == (CrtGeometry{1, 3, 4}));
        CHECK(!adjust.Due(2000 + kCrtSettleNs - 1, due));
        CHECK(adjust.Due(2000 + kCrtSettleNs, due) && due == (CrtGeometry{1, 3, 4}) && adjust.Applied() == due);
        CHECK(!adjust.Due(9 * kCrtSettleNs, due)); // (made already)
        for (int i = 0; i < 30; i++) {
            adjust.Press(CrtAction::Wider, 3000);
        }
        CHECK(adjust.Now().width == kCrtWiderSteps);
        for (int i = 0; i < 60; i++) {
            adjust.Press(CrtAction::Narrower, 3000);
        }
        CHECK(adjust.Now().width == -kCrtGeometrySteps && CrtHSize(adjust.Now()) >= 0.5);
        adjust.Press(CrtAction::Reset, 4000);
        CHECK(adjust.Now() == CrtGeometry{} && adjust.Was() == (CrtGeometry{1, 2, 3}));
        CHECK(adjust.Press(CrtAction::Cancel, 5000) == CrtPictureAdjust::Result::Cancelled && !adjust.IsOpen());
        std::vector<uint32_t> grid(384 * 224, 0);
        adjust.Draw(grid.data(), 384, 224);
        CHECK(grid[0] != 0 && grid[384 * 112 + 192] != 0); // (an edge drawn; the middle's mark)
        CHECK(recomp::text::TextWidth("A / Enter: keep   B / Esc: cancel", 1) + 12 <= 384);
    }
    CHECK(CrtHSize({5, 0, 0}) > 1.09 && CrtHSize({5, 0, 0}) < 1.11 && CrtHShift({0, 8, 0}, 2560, 384) == 107 && CrtHShift({0, -1, 0}, 384, 384) == -2);
    // (a place the mode has no room for: the last whole step that fits; one it has room for: itself)
    CHECK(CrtGeometryHeld({-10, 20, 25}, 2560, 320, 135, 2) == (CrtGeometry{-10, 8, 2}));
    CHECK(CrtGeometryHeld({0, -25, -20}, 2560, 384, -200, -15) == (CrtGeometry{0, -15, -15}));
    CHECK(CrtGeometryHeld({3, 8, -4}, 2560, 384, 107, -4) == (CrtGeometry{3, 8, -4}));
    // (the choices' words)
    CHECK(ArcadeBoardName(cps2) == "384 x 224");
    CHECK(ArcadeDescription(cps2).find("59.64 Hz") != std::string::npos && ArcadeDescription(cps2).find("240 lines") != std::string::npos);
    CHECK(ArcadeDescription(cave).find("240 lines (") == std::string::npos);
    // (the rest of the page: arcade_screen.h)
    CHECK(sizeof kMonitorNames / sizeof kMonitorNames[0] == static_cast<size_t>(kMonitorPresetCount));
    CHECK(SwitchresDescription(cps2).find("59.640 Hz") != std::string::npos);
    CHECK(BoardPaceDescription(cps2).find("0.6% off at 60 Hz") != std::string::npos);
    {
        // (no window: never an arcade mode, never paced by the screen; off Windows no Switchres)
        ArcadeScreen screen(cps2);
        ArcadeChoices choices;
        choices.mode = ArcadeMode::Board;
        CHECK(!screen.OnArcade(nullptr) && !screen.Paced(nullptr, choices, false));
#ifndef _WIN32
        MadeMode made;
        std::string error;
        CHECK(!SwitchresBuilt() && !SwitchresMake(0, kMonitorPresets[0], 384, 224, 59.637, made, error) && !error.empty() && !SwitchresActive());
        CHECK(!SwitchresMake(0, kMonitorPresets[1], 640, 480, 59.94, made, error, true) && !SwitchresActive());
#endif
        // (a board whose picture changes: kept; no window, so no mode made again)
        CHECK(!screen.SetBoard(nullptr, {352, 240, 59.826}) && screen.Board().lines == 240 && screen.Board().width == 352);
        screen.Close();
    }
    // (a mode made for a picture of other lines, or of another rate, is not one for it; other columns only for the
    // board's own resolution)
    const ArcadeBoard saturn{352, 240, 59.826}, saturn320{320, 240, 59.763};
    CHECK(!ArcadeModeOutdated(ArcadeMode::Super, saturn, saturn) && !ArcadeModeOutdated(ArcadeMode::Super, saturn, {320, 240, 59.8262}));
    CHECK(ArcadeModeOutdated(ArcadeMode::Super, saturn, saturn320) && ArcadeModeOutdated(ArcadeMode::Super, saturn, {352, 224, 59.826}));
    CHECK(ArcadeModeOutdated(ArcadeMode::Board, saturn, {320, 240, 59.826}) && !ArcadeModeOutdated(ArcadeMode::Off, saturn, saturn320));
    puts("arcade_sdl_test: all as it should be");
    return 0;
}
