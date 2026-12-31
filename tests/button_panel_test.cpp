// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// "Set up buttons" in the game (button_panel.h): the controller picked, each button taken in turn, an already-used
// button staying on the step (and moving when pressed again, re-asking the displaced one at the end), going back one
// step, leaving a button unset from the gamepad or keyboard, redoing any button alone from the gamepad in Test, the
// test's Keep and Start over, the bindings it leaves (another action that had the button loses it), and the panel drawn
// at each stage. With an argument, the drawings are written there as .ppm files at 1080p and CRT compact to look at.
#include "button_panel.h"
#include "../launcher/src/bindings.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#define CHECK(what)                                                                     \
    do {                                                                                \
        if (!(what)) {                                                                  \
            fprintf(stderr, "%s:%d: not so: %s\n", __FILE__, __LINE__, #what);         \
            exit(1);                                                                    \
        }                                                                               \
    } while (0)

using recomp::sdl::ButtonSetup;
using recomp::sdl::PanelInput;
using recomp::sdl::PanelPlace;

static SDL_Event Pad(SDL_JoystickID id, int button, bool down) {
    SDL_Event e = {};
    e.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
    e.gbutton.which = id;
    e.gbutton.button = static_cast<Uint8>(button);
    return e;
}
static SDL_Event Trigger(SDL_JoystickID id, int axis, int value) {
    SDL_Event e = {};
    e.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
    e.gaxis.which = id;
    e.gaxis.axis = static_cast<Uint8>(axis);
    e.gaxis.value = static_cast<Sint16>(value);
    return e;
}
static SDL_Event Key(SDL_Scancode key, bool down) {
    SDL_Event e = {};
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode = key;
    return e;
}
static ButtonSetup::Result Press(ButtonSetup &setup, SDL_JoystickID id, int button) {
    const ButtonSetup::Result result = setup.Event(Pad(id, button, true));
    setup.Event(Pad(id, button, false));
    return result;
}
static ButtonSetup::Result PressKey(ButtonSetup &setup, SDL_Scancode key) {
    const ButtonSetup::Result result = setup.Event(Key(key, true));
    setup.Event(Key(key, false));
    return result;
}

// The six buttons, Start, Coin and the directions, as cps2recomp's table has them (port/bindings.h)
enum { kUp, kDown, kLeft, kRight, kLp, kMp, kHp, kLk, kMk, kHk, kStart, kCoin, kPpp, kKkk, kActions };
static const char *kNames[kActions] = {"up", "down", "left", "right", "lp", "mp", "hp", "lk", "mk", "hk", "start", "coin", "ppp", "kkk"};

static std::vector<recomp::sdl::ButtonStep> Steps() {
    const int directions[4] = {kUp, kDown, kLeft, kRight};
    return recomp::sdl::SixButtonSteps({"Light punch", "Medium punch", "Hard punch", "Light kick", "Medium kick", "Hard kick"},
                                       {"LP", "MP", "HP", "LK", "MK", "HK"}, directions, {kLp, kMp, kHp, kLk, kMk, kHk}, kStart, kCoin);
}

static void WriteOne(const std::string &folder, const std::string &name, const ButtonSetup &setup, uint64_t ticks, bool crt) {
    const int w = crt ? 384 : 1920, h = crt ? 224 : 1080;
    std::vector<uint32_t> pixels(static_cast<size_t>(w) * h);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) { // (something like a game's picture under it)
            const uint32_t r = 40 + x * 120 / w, g = 70 + y * 100 / h, b = 140 - y * 60 / h;
            pixels[static_cast<size_t>(y) * w + x] = 0xFF000000u | (b << 16) | (g << 8) | r;
        }
    }
    setup.Draw(pixels.data(), w, h, ticks, crt);
    if (folder.empty()) {
        return;
    }
    FILE *f = fopen((folder + "/" + name + (crt ? "-crt" : "-1080p") + ".ppm").c_str(), "wb");
    CHECK(f);
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (uint32_t p : pixels) {
        const unsigned char rgb[3] = {static_cast<unsigned char>(p), static_cast<unsigned char>(p >> 8), static_cast<unsigned char>(p >> 16)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void Write(const std::string &folder, const char *name, const ButtonSetup &setup, uint64_t ticks) {
    WriteOne(folder, name, setup, ticks, false);
    WriteOne(folder, name, setup, ticks, true);
}

int main(int argc, char **argv) {
    const std::string folder = argc > 1 ? argv[1] : "";
    recomp::BindAction actions[kActions] = {};
    for (int i = 0; i < kActions; i++) {
        actions[i].name = kNames[i];
        actions[i].title = kNames[i];
    }
    // (the usual gamepad layout: punches West North RB, kicks South East RT; Start; Back a coin; ppp on LB)
    const recomp::PadInput usual[kActions] = {
        {SDL_GAMEPAD_BUTTON_DPAD_UP, -1}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, -1}, {SDL_GAMEPAD_BUTTON_DPAD_LEFT, -1},
        {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, -1}, {SDL_GAMEPAD_BUTTON_WEST, -1}, {SDL_GAMEPAD_BUTTON_NORTH, -1},
        {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, -1}, {SDL_GAMEPAD_BUTTON_SOUTH, -1}, {SDL_GAMEPAD_BUTTON_EAST, -1},
        {-1, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER}, {SDL_GAMEPAD_BUTTON_START, -1}, {SDL_GAMEPAD_BUTTON_BACK, -1},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, -1}, {},
    };
    const SDL_Scancode keys[kActions] = {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_A,
                                         SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C,
                                         SDL_SCANCODE_1, SDL_SCANCODE_5, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN};
    for (int i = 0; i < kActions; i++) {
        actions[i].key[0] = keys[i];
        actions[i].pad[0] = actions[i].pad[1] = usual[i];
    }
    const recomp::BindTable table{actions, kActions, 2};
    recomp::Bindings b = recomp::DefaultBindings(table);
    const SDL_JoystickID stick = 7, other = 9;
    auto playerOf = [&](SDL_JoystickID id) { return id == stick ? 1 : id == other ? -1 : 0; };
    auto current = [&](int player, bool gamepad, int action) {
        return gamepad ? PanelInput{b.pad[player][action].button, b.pad[player][action].axis, SDL_SCANCODE_UNKNOWN}
                       : PanelInput{-1, -1, b.key[player][action]};
    };

    // 1. Main flow: pick controller, directions, duplicate warning (does not skip), back one step,
    //    duplicate pressed twice (moves and re-asks at end), leave one unset, redo in Test from gamepad, Keep.
    ButtonSetup setup;
    setup.Start(Steps(), 2, playerOf, current);
    CHECK(setup.IsOpen() && setup.stage() == ButtonSetup::Stage::Pick);
    Write(folder, "01-pick", setup, 0);
    Press(setup, other, SDL_GAMEPAD_BUTTON_SOUTH); // (nobody's: it says so)
    CHECK(setup.stage() == ButtonSetup::Stage::Pick);
    setup.Event(Pad(stick, SDL_GAMEPAD_BUTTON_SOUTH, true)); // (picks it; held, so not yet the first button)
    CHECK(setup.stage() == ButtonSetup::Stage::Buttons && setup.Gamepad() && setup.Player() == 1);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].place == PanelPlace::Up);
    setup.Event(Pad(stick, SDL_GAMEPAD_BUTTON_SOUTH, true));
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].place == PanelPlace::Up);
    setup.Event(Pad(stick, SDL_GAMEPAD_BUTTON_SOUTH, false));
    Write(folder, "02-up", setup, 0);
    Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_UP);   // Up
    Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_DOWN); // Down
    setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_LEFTX, -30000)); // Left: the stick, kept as it was
    setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_LEFTX, -31000)); // (still pushed: once)
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].place == PanelPlace::Right);
    setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_LEFTX, 0));
    Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_RIGHT); // Right
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kLp);
    Write(folder, "03-light-punch", setup, 0);
    Press(setup, other, SDL_GAMEPAD_BUTTON_EAST); // (another controller: not this one's)
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kLp);
    Press(setup, stick, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER); // LP = LB

    // On Medium punch: press DPAD_RIGHT (already used for → (move right)) -> MUST NOT skip or advance!
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kMp);
    Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    CHECK(setup.stage() == ButtonSetup::Stage::Buttons);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kMp);
    Write(folder, "04-conflict-right", setup, 0);

    // Press another unused button (West) -> clears conflict and advances to HP
    Press(setup, stick, SDL_GAMEPAD_BUTTON_WEST); // MP = West
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kHp);

    // Back one step (Select): returns to MP, change it back or keep it
    Press(setup, stick, SDL_GAMEPAD_BUTTON_BACK);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kMp);
    Press(setup, stick, SDL_GAMEPAD_BUTTON_WEST); // confirm MP = West again
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kHp);

    // HP: a trigger
    setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 30000));
    setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 31000)); // (still the same press)
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kLk);
    setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0));

    // LK = South
    Press(setup, stick, SDL_GAMEPAD_BUTTON_SOUTH);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kMk);

    // MK: press West (currently MP) ONCE -> stays on MK
    Press(setup, stick, SDL_GAMEPAD_BUTTON_WEST);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kMk);
    // Press West a SECOND time -> moves West to MK, clears MP, queues MP to be asked again at the end!
    Press(setup, stick, SDL_GAMEPAD_BUTTON_WEST);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kHk);

    // HK: leave unset from gamepad using Start!
    Press(setup, stick, SDL_GAMEPAD_BUTTON_START);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kStart);
    Write(folder, "05-after-unset", setup, 0);

    // Start = Start, Coin = Back (Select)
    Press(setup, stick, SDL_GAMEPAD_BUTTON_START);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kCoin);
    Press(setup, stick, SDL_GAMEPAD_BUTTON_BACK);

    // Now the displaced MP must be asked again at the end before Test!
    CHECK(setup.stage() == ButtonSetup::Stage::Buttons);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kMp);
    Write(folder, "06-reask-mp", setup, 0);
    Press(setup, stick, SDL_GAMEPAD_BUTTON_NORTH); // MP = North

    // Now we arrive at Test, with HK still unset!
    CHECK(setup.stage() == ButtonSetup::Stage::Test);
    Write(folder, "07-test-unset", setup, 0);

    // Pressing South in free-test mode lights up LK, stays in Test
    Press(setup, stick, SDL_GAMEPAD_BUTTON_SOUTH);
    CHECK(setup.stage() == ButtonSetup::Stage::Test);

    // Pressing D-pad Down in Test focuses the first unset button (HK)!
    Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    Write(folder, "08-test-focused", setup, 0);
    // Pressing South (A) redoes just HK!
    Press(setup, stick, SDL_GAMEPAD_BUTTON_SOUTH);
    CHECK(setup.stage() == ButtonSetup::Stage::Buttons);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kHk);
    // Bind HK = East -> returns directly to Test!
    Press(setup, stick, SDL_GAMEPAD_BUTTON_EAST);
    CHECK(setup.stage() == ButtonSetup::Stage::Test);
    // Press East (B) to clear focus back to free test mode
    Press(setup, stick, SDL_GAMEPAD_BUTTON_EAST);
    Write(folder, "09-test-all-set", setup, 0);

    // Start keeps everything
    CHECK(Press(setup, stick, SDL_GAMEPAD_BUTTON_START) == ButtonSetup::Result::Done && !setup.IsOpen());

    const std::vector<recomp::sdl::ButtonGiven> given = setup.Given();
    CHECK(given.size() == 12);
    const auto changed = recomp::sdl::ApplyButtonSetup(b, table, setup.Player(), true, given);
    CHECK(b.pad[1][kLp] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, -1}));
    CHECK(b.pad[1][kMp] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_NORTH, -1}));
    CHECK(b.pad[1][kHp] == (recomp::PadInput{-1, SDL_GAMEPAD_AXIS_LEFT_TRIGGER}));
    CHECK(b.pad[1][kLk] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_SOUTH, -1}));
    CHECK(b.pad[1][kMk] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_WEST, -1}));
    CHECK(b.pad[1][kHk] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_EAST, -1}));
    CHECK(b.pad[1][kPpp] == recomp::PadInput{}); // (LB is LP's now)
    CHECK(b.pad[1][kUp] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_DPAD_UP, -1}));
    CHECK(b.pad[1][kLeft] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_DPAD_LEFT, -1})); // (the stick: as it was)
    CHECK(b.pad[0][kLp] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_WEST, -1})); // (player 1's: as it was)
    CHECK(changed.size() == 5); // LP HP MK HK ppp (MP stayed North, LK/Start/Coin stayed as they were)

    // 2. Test leaving a button unset and keeping it unset all the way through ApplyButtonSetup
    {
        recomp::Bindings b2 = recomp::DefaultBindings(table);
        auto cur2 = [&](int player, bool gamepad, int action) {
            return gamepad ? PanelInput{b2.pad[player][action].button, b2.pad[player][action].axis, SDL_SCANCODE_UNKNOWN}
                           : PanelInput{-1, -1, b2.key[player][action]};
        };
        setup.Start(Steps(), 2, playerOf, cur2);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_SOUTH);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_UP);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_WEST);  // LP
        Press(setup, stick, SDL_GAMEPAD_BUTTON_NORTH); // MP
        Press(setup, stick, SDL_GAMEPAD_BUTTON_START); // HP: left unset!
        Press(setup, stick, SDL_GAMEPAD_BUTTON_SOUTH); // LK
        Press(setup, stick, SDL_GAMEPAD_BUTTON_EAST);  // MK
        Press(setup, stick, SDL_GAMEPAD_BUTTON_START); // HK: left unset!
        Press(setup, stick, SDL_GAMEPAD_BUTTON_START); // Start
        Press(setup, stick, SDL_GAMEPAD_BUTTON_BACK);  // Coin
        CHECK(setup.stage() == ButtonSetup::Stage::Test);
        CHECK(Press(setup, stick, SDL_GAMEPAD_BUTTON_START) == ButtonSetup::Result::Done);
        recomp::sdl::ApplyButtonSetup(b2, table, 1, true, setup.Given());
        CHECK(b2.pad[1][kHp] == recomp::PadInput{});
        CHECK(b2.pad[1][kHk] == recomp::PadInput{});
        CHECK(b2.pad[1][kLp] == (recomp::PadInput{SDL_GAMEPAD_BUTTON_WEST, -1}));
    }

    // 3. The sticks: the right one, pushed in Pick to choose the controller, for the directions, each once a push; a
    // diagonal's other axis is not the next one's
    {
        const auto right = [](bool vertical, bool positive) {
            return recomp::PadInput{-1, recomp::StickInput(vertical ? SDL_GAMEPAD_AXIS_RIGHTY : SDL_GAMEPAD_AXIS_RIGHTX, positive)};
        };
        const auto left = [](bool vertical, bool positive) {
            return recomp::PadInput{-1, recomp::StickInput(vertical ? SDL_GAMEPAD_AXIS_LEFTY : SDL_GAMEPAD_AXIS_LEFTX, positive)};
        };
        const auto push = [&](int axis, int value) {
            setup.Event(Trigger(stick, axis, value));
            setup.Event(Trigger(stick, axis, 0));
        };
        recomp::Bindings kept = b;
        setup.Start(Steps(), 2, playerOf, current);
        setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_RIGHTY, -30000));
        CHECK(setup.stage() == ButtonSetup::Stage::Buttons && setup.Player() == 1 && setup.Step() == 0);
        setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_RIGHTY, -31000));
        CHECK(setup.Step() == 0);
        setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_RIGHTY, 0));
        setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_RIGHTY, -30000)); // Up
        setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_RIGHTX, 30000));  // (a diagonal)
        CHECK(setup.Step() == 1);
        setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_RIGHTX, 0));
        setup.Event(Trigger(stick, SDL_GAMEPAD_AXIS_RIGHTY, 0));
        push(SDL_GAMEPAD_AXIS_RIGHTY, 30000);  // Down
        push(SDL_GAMEPAD_AXIS_RIGHTX, -30000); // Left
        push(SDL_GAMEPAD_AXIS_RIGHTX, 30000);  // Right
        CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kLp);
        recomp::sdl::ApplyButtonSetup(b, table, 1, true, setup.Given());
        CHECK(b.pad[1][kUp] == right(true, false) && b.pad[1][kDown] == right(true, true));
        CHECK(b.pad[1][kLeft] == right(false, false) && b.pad[1][kRight] == right(false, true));
        // The left one a quarter turned (a screen held upright): each way the direction it was pushed for
        setup.Start(Steps(), 2, playerOf, current);
        push(SDL_GAMEPAD_AXIS_LEFTX, -30000); // (picks it)
        push(SDL_GAMEPAD_AXIS_LEFTX, -30000); // Up
        push(SDL_GAMEPAD_AXIS_LEFTX, 30000);  // Down
        push(SDL_GAMEPAD_AXIS_LEFTY, 30000);  // Left
        push(SDL_GAMEPAD_AXIS_LEFTY, -30000); // Right
        CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kLp);
        recomp::sdl::ApplyButtonSetup(b, table, 1, true, setup.Given());
        CHECK(b.pad[1][kUp] == left(false, false) && b.pad[1][kDown] == left(false, true));
        CHECK(b.pad[1][kLeft] == left(true, true) && b.pad[1][kRight] == left(true, false));
        // ... and back: each its own way again
        setup.Start(Steps(), 2, playerOf, current);
        push(SDL_GAMEPAD_AXIS_LEFTX, -30000);
        push(SDL_GAMEPAD_AXIS_LEFTY, -30000);
        push(SDL_GAMEPAD_AXIS_LEFTY, 30000);
        push(SDL_GAMEPAD_AXIS_LEFTX, -30000);
        push(SDL_GAMEPAD_AXIS_LEFTX, 30000);
        CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].action == kLp);
        recomp::sdl::ApplyButtonSetup(b, table, 1, true, setup.Given());
        for (int way = 0; way < 4; way++) {
            const recomp::PadInput own = left(way < 2, way % 2 == 1);
            CHECK(b.pad[1][kUp + way] == own || (b.pad[1][kUp + way] == recomp::PadInput{} && !recomp::PlayerHasInput(b, table, 1, own)));
        }
        b = kept;
    }

    // 4. Guide leaves with nothing changed; so does Esc
    setup.Start(Steps(), 2, playerOf, current);
    Press(setup, stick, SDL_GAMEPAD_BUTTON_NORTH);
    CHECK(Press(setup, stick, SDL_GAMEPAD_BUTTON_GUIDE) == ButtonSetup::Result::Cancelled && !setup.IsOpen());
    setup.Start(Steps(), 2, playerOf, current);
    CHECK(setup.Event(Key(SDL_SCANCODE_ESCAPE, true)) == ButtonSetup::Result::Cancelled);

    // 5. The mouse: a click off the card leaves, as does Back; a right click too
    {
        const recomp::sdl::MenuPlace place{0, 0, 1152, 672, 1152, 672};
        auto click = [&](float x, float y, Uint8 button) {
            SDL_Event e{};
            e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            e.button.button = button;
            e.button.x = x;
            e.button.y = y;
            return setup.Event(e, nullptr, &place);
        };
        std::vector<uint32_t> pixels(1152 * 672);
        setup.Start(Steps(), 2, playerOf, current);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_NORTH);
        setup.Draw(pixels.data(), 1152, 672, 0);
        CHECK(click(600, 400, SDL_BUTTON_LEFT) == ButtonSetup::Result::Open); // (on the card: nothing)
        CHECK(click(4, 4, SDL_BUTTON_LEFT) == ButtonSetup::Result::Cancelled);
        setup.Start(Steps(), 2, playerOf, current);
        Press(setup, stick, SDL_GAMEPAD_BUTTON_NORTH);
        setup.Draw(pixels.data(), 1152, 672, 0);
        // Card at 1152x672 (u = 0.933): pw = 914, ph = 597, px = 119, py = 37; Back is near (150, 65)
        CHECK(click(155, 65, SDL_BUTTON_LEFT) == ButtonSetup::Result::Cancelled); // (Back)
        setup.Start(Steps(), 2, playerOf, current);
        CHECK(click(600, 400, SDL_BUTTON_RIGHT) == ButtonSetup::Result::Cancelled);
    }

    // 6. The keyboard, player 1's: 1 picks it, Backspace goes back, Tab leaves unset, duplicate key stays, Coin starts over
    setup.Start(Steps(), 2, playerOf, current);
    CHECK(setup.Event(Key(SDL_SCANCODE_7, true)) == ButtonSetup::Result::Open && setup.stage() == ButtonSetup::Stage::Pick);
    setup.Event(Key(SDL_SCANCODE_1, true));
    CHECK(setup.stage() == ButtonSetup::Stage::Buttons && !setup.Gamepad() && setup.Player() == 0);
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].place == PanelPlace::Up);
    Write(folder, "10-keyboard-up", setup, 0);
    setup.Event(Key(SDL_SCANCODE_1, false));
    PressKey(setup, SDL_SCANCODE_W); // Up
    PressKey(setup, SDL_SCANCODE_W); // Down: duplicate W -> stays on Down
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].place == PanelPlace::Down);
    PressKey(setup, SDL_SCANCODE_BACKSPACE); // Back -> Up
    CHECK(setup.Steps()[static_cast<size_t>(setup.Step())].place == PanelPlace::Up);
    PressKey(setup, SDL_SCANCODE_W); // Up
    const SDL_Scancode rest[] = {SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_U, SDL_SCANCODE_I,
                                 SDL_SCANCODE_O, SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L, SDL_SCANCODE_RETURN, SDL_SCANCODE_5};
    for (SDL_Scancode key : rest) {
        PressKey(setup, key);
    }
    CHECK(setup.stage() == ButtonSetup::Stage::Test);
    setup.Event(Key(SDL_SCANCODE_5, true)); // Coin: start over
    CHECK(setup.stage() == ButtonSetup::Stage::Buttons);
    setup.Event(Key(SDL_SCANCODE_5, false));
    const SDL_Scancode typed[] = {SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_U, SDL_SCANCODE_I,
                                  SDL_SCANCODE_O, SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L, SDL_SCANCODE_RETURN, SDL_SCANCODE_5};
    for (SDL_Scancode key : typed) {
        PressKey(setup, key);
    }
    CHECK(setup.Event(Key(SDL_SCANCODE_RETURN, true)) == ButtonSetup::Result::Done);
    recomp::sdl::ApplyButtonSetup(b, table, 0, false, setup.Given());
    CHECK(b.key[0][kUp] == SDL_SCANCODE_W && b.key[0][kDown] == SDL_SCANCODE_S && b.key[0][kLp] == SDL_SCANCODE_U);
    CHECK(b.key[0][kStart] == SDL_SCANCODE_RETURN && b.key[0][kCoin] == SDL_SCANCODE_5);
    CHECK(b.key[0][kMp] == SDL_SCANCODE_I && b.key[0][kHk] == SDL_SCANCODE_L);

    // 7. One row of four (a Neo Geo panel's A B C D): the whole way through, with its own table's buttons
    {
        enum { nUp, nDown, nLeft, nRight, nA, nB, nC, nD, nStart, nCoin, nActions };
        const char *nNames[nActions] = {"up", "down", "left", "right", "a", "b", "c", "d", "start", "select"};
        recomp::BindAction na[nActions] = {};
        for (int i = 0; i < nActions; i++) {
            na[i].name = nNames[i];
            na[i].title = nNames[i];
            na[i].pad[0] = na[i].pad[1] = recomp::PadInput{SDL_GAMEPAD_BUTTON_SOUTH + (i % 4), -1};
        }
        const recomp::BindTable ntable{na, nActions, 2};
        recomp::Bindings nb = recomp::DefaultBindings(ntable);
        auto ncurrent = [&](int player, bool gamepad, int action) {
            return gamepad ? PanelInput{nb.pad[player][action].button, nb.pad[player][action].axis, SDL_SCANCODE_UNKNOWN}
                           : PanelInput{-1, -1, nb.key[player][action]};
        };
        const int dirs[4] = {nUp, nDown, nLeft, nRight};
        auto nsteps = recomp::sdl::SixButtonSteps({"A", "B", "C", "D"}, {"A", "B", "C", "D"}, dirs, {nA, nB, nC, nD}, nStart, nCoin);
        ButtonSetup row;
        row.Start(nsteps, 2, playerOf, ncurrent, recomp::sdl::PanelLayout{4, 1});
        Press(row, stick, SDL_GAMEPAD_BUTTON_EAST); // pick player 2's gamepad
        CHECK(row.stage() == ButtonSetup::Stage::Buttons && row.Gamepad());
        const int pads[] = {SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT,
                            SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
                            SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_BACK};
        for (int i = 0; i < 5; i++) {
            Press(row, stick, pads[i]);
        }
        Write(folder, "11-row4-b", row, 0);
        for (int i = 5; i < 10; i++) {
            Press(row, stick, pads[i]);
        }
        CHECK(row.stage() == ButtonSetup::Stage::Test);
        Write(folder, "12-row4-test", row, 0);
        CHECK(row.Event(Pad(stick, SDL_GAMEPAD_BUTTON_START, true)) == ButtonSetup::Result::Done);
        recomp::sdl::ApplyButtonSetup(nb, ntable, 1, true, row.Given());
        CHECK(nb.pad[1][nA].button == SDL_GAMEPAD_BUTTON_NORTH && nb.pad[1][nB].button == SDL_GAMEPAD_BUTTON_WEST);
        CHECK(nb.pad[1][nD].button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER && nb.pad[1][nCoin].button == SDL_GAMEPAD_BUTTON_BACK);
        // (the default layout is still two rows of three)
        CHECK(recomp::sdl::PanelLayout{}.columns == 3 && recomp::sdl::PanelLayout{}.rows == 2);
    }
    printf("button_panel_test: ok\n");
    return 0;
}
