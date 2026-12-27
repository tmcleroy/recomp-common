// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A front end of the port's own (launcher.cmake's LAUNCHER_FRONT): the port's sources define these, and the launcher's
// window is drawn by them in place of the layouts here. The App stays what it is: the games, their files, starting them,
// the settings kept, and its pages (App::page), which the front end shows where it likes. A friend of App.

class App;

namespace launcher {

struct Front {
    // The window's contents, each frame (Big Picture is still App's own, and what App does before drawing is done)
    static void frame(App& app);
    // Its own fonts, added to ImGui's atlas: after each ui::load_fonts, which empties it
    static void fonts();
};

}  // namespace launcher
