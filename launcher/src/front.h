// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A front end of the port's own (launcher.cmake's LAUNCHER_FRONT): the port's sources define these, and the launcher's
// window is drawn by them in place of the layouts here. The App stays what it is: the games, their files, starting them,
// the settings kept, and its pages (App::page), which the front end shows where it likes. A friend of App.

#include <filesystem>
#include <string>
#include <vector>

class App;

namespace launcher {

struct Front {
    // The window's contents, each frame (what App does before drawing is done)
    static void frame(App& app);
    // The same in Big Picture, full screen (App::open_big_picture, close_big_picture), and its controls, the keyboard's and a
    // gamepad's, as they are pressed or held (big_picture.cpp). What Back does is its own to say: close_big_picture leaves it.
    enum class Do {
        Left, Right, Up, Down, Accept, Back,
        LettersBack, LettersOn, // (the shoulder buttons, Page Up and Down)
        FastBack, FastOn,       // (the triggers)
        First, Last,            // (Home and End)
        West, North, Start,     // (those buttons)
        Search, Filter,         // (Ctrl+F, Tab)
        Remove,                 // (Delete)
        Erase, Type,            // (while it takes text: Backspace, and `what`, a character)
        Along,                  // (the wheel: `what` games along)
    };
    static void big_picture(App& app);
    static void big_picture_do(App& app, Do control, int what = 0);
    // What takes the keys and buttons there: its controls; its controls and text; or Dear ImGui, for one of App's own pages
    enum class Keys { Controls, Text, Page };
    static Keys big_picture_keys(const App& app);
    // Its own fonts, added to ImGui's atlas: after each ui::load_fonts, which empties it
    static void fonts();
    // Before anything of the player's is read, moved or written, --play's start too: `home`, the collection's folder;
    // `beside`, each game's as the launchers of before kept it, beside that one (there or not: nothing has been made or
    // joined yet); `program`, the launcher's. It may set recomp::FoldersStay (folders.h). `shown`: a window may be (not for
    // pictures)
    static void before_folders(const std::filesystem::path& home, const std::vector<std::filesystem::path>& beside,
                               const std::filesystem::path& program, bool shown);
    // On the updater's thread, the new version downloaded and checked and no file of this one's replaced yet: "" to go on, or
    // why not (nothing is changed then)
    static std::string before_update();
    // The updater, made and not looked for anything yet: what the port tells it (Updater's hooks, update.h)
    static void updates(class Updater& updater);
    // Cards of its own on the Tools page, over the covers'
    static void tools_cards(App& app, float width);
};

}  // namespace launcher
