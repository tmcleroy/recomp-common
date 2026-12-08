// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// Full screen as a borderless window (borderless.h), with SDL's dummy video driver: no screen needed. On SDL 3, and on
// SDL 2 through recomp-common/sdl2.
#include "../src/borderless.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>

using namespace recomp::sdl;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                                    \
            exit(1);                                                                                                   \
        }                                                                                                              \
    } while (0)

int main() {
    CHECK(BorderlessDescription().find("Full screen, F11 and Alt+Enter.") != std::string::npos);
    CHECK(BorderlessDescription("F11", true).find("Arcade monitor") != std::string::npos);
    CHECK(BorderlessDescription("", false).find("launcher's Full screen.") != std::string::npos);

    SDL_SetHint("SDL_VIDEODRIVER", "dummy");
#if SDL_MAJOR_VERSION == 2
    const bool started = SDL_Init(SDL_INIT_VIDEO) == 0;
#else
    const bool started = SDL_Init(SDL_INIT_VIDEO);
#endif
    if (!started) {
        printf("borderless_test: skipped (no dummy video: %s)\n", SDL_GetError());
        return 0;
    }
#if SDL_MAJOR_VERSION == 2
    SDL_Window *window = SDL_CreateWindow("test", 100, 120, 640, 480, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
#else
    SDL_Window *window = SDL_CreateWindow("test", 640, 480, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
    SDL_SetWindowPosition(window, 100, 120);
#endif
    CHECK(window);
    SDL_SyncWindow(window);
    int x0 = 0, y0 = 0, w0 = 0, h0 = 0;
    SDL_GetWindowPosition(window, &x0, &y0);
    SDL_GetWindowSize(window, &w0, &h0);

    BorderlessWindow borderless;
    const SDL_DisplayID display = BorderlessWindow::DisplayOf(window);
    CHECK(display != 0);
    SDL_Rect bounds{};
    CHECK(SDL_GetDisplayBounds(display, &bounds));

    // a window: nothing to leave
    CHECK(!borderless.IsFullScreen(window));
    borderless.Go(window, false, true, display);
    CHECK(!borderless.On());

    // borderless: the screen covered, no SDL full screen, the exclusive hook never called
    int calls = 0;
    borderless.Go(window, true, true, display, [&](SDL_Window *, bool) { calls++; });
    CHECK(borderless.On());
    CHECK(borderless.IsFullScreen(window));
    CHECK(!(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
    CHECK(calls == 0);
    int w = 0, h = 0;
    SDL_GetWindowSize(window, &w, &h);
    CHECK(w == bounds.w && h == bounds.h);
#if SDL_MAJOR_VERSION != 2 // (SDL 2's dummy driver keeps no border flag)
    CHECK(SDL_GetWindowFlags(window) & SDL_WINDOW_BORDERLESS);
#endif

    // the same again: nothing
    borderless.Go(window, true, true, display, [&](SDL_Window *, bool) { calls++; });
    CHECK(calls == 0 && borderless.On());

    // the choice changed while full screen: SDL's own instead, the window put back first
    bool entered = false;
    borderless.Go(window, true, false, display, [&](SDL_Window *, bool full) {
        calls++;
        entered = full;
    });
    CHECK(!borderless.On());
    CHECK(calls == 1 && entered);
    CHECK(borderless.IsFullScreen(window));
    CHECK(!(SDL_GetWindowFlags(window) & SDL_WINDOW_BORDERLESS));

    // a window again: the hook told it was left
    borderless.Go(window, false, false, display, [&](SDL_Window *, bool full) {
        calls++;
        entered = full;
    });
    CHECK(calls == 2 && !entered);
    CHECK(!borderless.IsFullScreen(window));

    // borderless and back: where it was and as large
    borderless.Go(window, true, true, display);
    borderless.Go(window, false, true, display);
    int x = 0, y = 0;
    SDL_GetWindowPosition(window, &x, &y);
    SDL_GetWindowSize(window, &w, &h);
    CHECK(x == x0 && y == y0 && w == w0 && h == h0);
    CHECK(!(SDL_GetWindowFlags(window) & SDL_WINDOW_BORDERLESS));
    CHECK(!borderless.IsFullScreen(window));

    SDL_DestroyWindow(window);
    SDL_Quit();
    printf("borderless_test%s: all as it should be\n", SDL_MAJOR_VERSION == 2 ? " (SDL 2)" : "");
    return 0;
}
