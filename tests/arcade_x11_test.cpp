// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// The modes made on X11 (src/arcade_x11.h, arcade_screen.cpp with Switchres), on an X server with a screen that isn't
// there: tests/arcade_x11/run.sh starts it, and runs this with a window manager and without, and with a driver that
// refuses each mode (REFUSED=1).
#include "arcade_screen.h"

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace recomp::sdl;

static int failures = 0;
static void Check(bool ok, const std::string &what) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    failures += !ok;
}
// What the server shows, as xrandr says it: "2560x240 (modes made: 1)"
static std::string Shown() {
    std::string text;
    FILE *pipe = popen("unset LD_LIBRARY_PATH; xrandr | awk '/ connected/{for(i=1;i<=NF;i++)if($i~/^[0-9]+x[0-9]+\\+/){split($i,a,\"+\");print a[1];exit}}'; "
                       "xrandr | grep -c recomp-", "r");
    char line[128];
    while (pipe && fgets(line, sizeof line, pipe)) {
        text += text.empty() ? "" : " ";
        text += line;
        text.erase(text.find_last_not_of('\n') + 1);
    }
    pclose(pipe);
    return text;
}
static void Settle(SDL_Window *window, SDL_Renderer *renderer) {
    for (int i = 0; i < 30; i++) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
        }
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
        SDL_Delay(10);
    }
    (void)window;
}

int main() {
    const bool refused = getenv("REFUSED"), manager = getenv("MANAGER");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        printf("SDL: %s\n", SDL_GetError());
        return 1;
    }
    Check(SwitchresBuilt(), "Switchres is built in");
    const std::string desktop = Shown();
    Check(desktop == "640x480 0", "the desktop to begin with: " + desktop);
    // (the boards' lines and rates: a CV1000, a CPS-2, and a rate far from the desktop's)
    const ArcadeBoard boards[] = {{320, 240, 60.018}, {384, 224, 59.637}, {320, 240, 54.0}};
    for (const ArcadeBoard &board : boards) {
        for (int output = 1; output <= 2; output++) {
            ArcadeScreen screen(board);
            ArcadeChoices choices;
            choices.mode = CrtMode(output);
            choices.screen = CrtScreen(0, output);
            choices.switchres = true;
            choices.monitor = CrtMonitorPreset(output);
            SDL_Window *window = SDL_CreateWindow("test", 400, 300, SDL_WINDOW_RESIZABLE);
            SDL_Renderer *renderer = SDL_CreateRenderer(window, "software");
            screen.SetFullscreen(window, choices, true);
            SDL_SetWindowFullscreen(window, true);
            SDL_SyncWindow(window);
            Settle(window, renderer);
            int w = 0, h = 0;
            SDL_GetWindowSizeInPixels(window, &w, &h);
            const std::string want = "2560x" + std::to_string(board.lines);
            if (refused) {
                Check(!SwitchresActive() && Shown() == desktop, "refused: the desktop again: " + Shown());
            } else {
                Check(SwitchresActive() && Shown() == want + " 1", "the mode made: " + Shown());
                if (manager) {
                    Check(w == 2560 && h == board.lines, "the window fills it: " + std::to_string(w) + "x" + std::to_string(h));
                    Check(screen.OnArcade(window), "and is known to be on it");
                }
                CrtGeometry geometry;
                geometry.across = 3;
                geometry.width = -2;
                Check(screen.SetGeometry(geometry) && Shown() == want + " 1", "made again for the CRT picture: " + Shown());
                Check(SwitchresHeld(geometry) == geometry, "with room for it");
                geometry = {-kCrtGeometrySteps, kCrtGeometrySteps, kCrtGeometrySteps};
                Check(screen.SetGeometry(geometry) && Shown() == want + " 1", "made at the furthest steps: " + Shown());
                const CrtGeometry held = SwitchresHeld(geometry);
                Check(held.width == geometry.width && held.across > 0 && held.across < geometry.across && held.down > 0 && held.down <= geometry.down,
                      "held where there is no room: " + std::to_string(held.across) + ", " + std::to_string(held.down));
                Settle(window, renderer);
                SDL_GetWindowSizeInPixels(window, &w, &h);
                Check(!manager || (w == 2560 && h == board.lines), "the window still fills it");
            }
            // (out of full screen and in again, as F11 does)
            SDL_SetWindowFullscreen(window, false);
            SDL_SyncWindow(window);
            screen.SetFullscreen(window, choices, false);
            Settle(window, renderer);
            Check(Shown() == desktop, "a window: the desktop as it was: " + Shown());
            screen.SetFullscreen(window, choices, true);
            SDL_SetWindowFullscreen(window, true);
            Settle(window, renderer);
            Check(SwitchresActive() != refused, "full screen again");
            screen.Close();
            Check(Shown() == desktop, "the end: the desktop as it was: " + Shown());
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
        }
    }
    SDL_Quit();
    printf(failures ? "arcade_x11_test: %d failed\n" : "arcade_x11_test: all as it should be\n", failures);
    return failures != 0;
}
