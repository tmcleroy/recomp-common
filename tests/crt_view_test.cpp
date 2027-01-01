// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// The CRT launcher's picture (launcher/src/crt_view.h): its size on every kind of screen, and drawn at each of them
#include "crt_view.h"

#include <algorithm>
#include <cstdio>

static int failures = 0;
#define CHECK(x)                                                                    \
    do {                                                                            \
        if (!(x)) {                                                                 \
            std::fprintf(stderr, "crt_view_test: %d: %s\n", __LINE__, #x);          \
            failures++;                                                             \
        }                                                                           \
    } while (0)

int main() {
    using namespace launcher::crt;
    const auto is = [](const Fit& f, int x, int y, int width, int height, int w, int h) {
        return f.x == x && f.y == y && f.width == width && f.height == height && f.w == w && f.h == h;
    };
    // (a CRT's screens are filled, each of the picture's lines a whole number of the screen's)
    CHECK(is(fit_screen(640, 480, 0), 0, 0, 640, 480, 320, 240));
    CHECK(is(fit_screen(320, 240, 0), 0, 0, 320, 240, 320, 240));
    CHECK(is(fit_screen(2560, 240, 0), 0, 0, 2560, 240, 320, 240));
    CHECK(is(fit_screen(2560, 240, 90), 0, 0, 2560, 240, 240, 320));
    CHECK(is(fit_screen(1920, 224, 270), 0, 0, 1920, 224, 224, 320));
    CHECK(is(fit_screen(720, 576, 0), 0, 0, 720, 576, 360, 288));
    CHECK(is(fit_screen(512, 384, 0), 0, 0, 512, 384, 512, 384));
    CHECK(is(fit_screen(2560, 384, 90), 0, 0, 2560, 384, 384, 512));
    CHECK(is(fit_screen(640, 480, -90), 0, 0, 640, 480, 240, 320));
    // (a flat panel: 4:3 in its middle; one on its side already: 3:4, upright)
    CHECK(is(fit_screen(1920, 1080, 0), 240, 0, 1440, 1080, 360, 270));
    CHECK(is(fit_screen(1080, 1920, 0), 0, 240, 1080, 1440, 270, 360));

    // (the edges: a monitor's seen from a picture turned on it, and back; changed until a limit)
    const Edges monitor{1, 2, 3, 4};
    CHECK((turned_edges(monitor, 0) == monitor) && (turned_edges(monitor, 90) == Edges{2, 3, 4, 1}));
    for (int turn : {0, 90, 180, 270}) {
        CHECK(turned_edges(turned_edges(monitor, turn), -turn) == monitor);
    }
    CHECK(turned_edges(usual_edges(320, 240), 90) == usual_edges(240, 320));
    Edges edges;
    CHECK(change_edges(edges, 240, 320, 1, 0, 0, 0) && (edges == Edges{0, -1, 0, -1}));
    CHECK(change_edges(edges, 240, 320, 0, 0, 1, 2) && (edges == Edges{2, -2, -2, 0}));
    edges = {};
    int steps = 0;
    while (change_edges(edges, 240, 320, 0, 0, 0, -1)) steps++;
    CHECK(steps == 14);
    CHECK(!change_edges(edges, 240, 320, 0, 1, 0, 0) && edges.top == -14);

    Picture tall, wide;
    tall.w = 240, tall.h = 320, tall.serial = 1;
    tall.pixels.assign(240 * 320, 0xFF0000FFu);
    wide.w = 384, wide.h = 224, wide.aspect = 7.0 / 9, wide.serial = 2;
    wide.pixels.assign(384 * 224, 0xFF0000FFu);
    View view;
    for (const auto& size : {std::pair{320, 240}, {320, 224}, {240, 320}, {224, 320}, {360, 288}, {288, 270}, {20, 10}, {1, 1}}) {
        for (int games : {0, 1, 3, 400}) {
            for (const Picture* picture : {static_cast<const Picture*>(nullptr), static_cast<const Picture*>(&tall), static_cast<const Picture*>(&wide)}) {
                for (int kind = 0; kind < 4; kind++) {
                    Model model;
                    model.title = "Example";
                    model.play = "Jugar", model.menu = "Menú", model.page = "페이지";
                    model.empty = "No games are set up yet. Choose their files in the full launcher.";
                    for (int i = 0; i < games; i++) {
                        model.names.push_back("A game whose name is too long for its row, whatever the screen " + std::to_string(i));
                    }
                    model.chosen = static_cast<size_t>(std::max(0, games - 1));
                    model.version = "Version 1.5 (Japan, a long one that does not fit)";
                    model.versions = kind == 1;
                    model.note = kind == 2 ? "It did not start, and this says why at some length." : "";
                    model.single = kind == 3;
                    model.picture = picture;
                    model.menu_open = kind == 1;
                    model.sizing = kind == 1 && games == 3;
                    model.edges = games == 3 ? Edges{34, 34, 34, 34} : games == 1 ? Edges{-10, -10, -10, -10} : Edges{};
                    model.lines = {{"Screen", "Top to the right"}, {"Quit", "", true}};
                    // (guard pixels before and after: nothing is written outside; the sanitizer sees what is read)
                    const size_t count = static_cast<size_t>(size.first) * static_cast<size_t>(size.second);
                    std::vector<uint32_t> pixels(count + 2, 0x12345678u);
                    for (double seconds : {0.0, 2.0, 1000.3}) {
                        view.draw(model, seconds, pixels.data() + 1, size.first, size.second);
                    }
                    CHECK(pixels.front() == 0x12345678u && pixels.back() == 0x12345678u);
                    CHECK(std::all_of(pixels.begin() + 1, pixels.end() - 1, [](uint32_t p) { return p >> 24 == 0xFF; }));
                    // (the overscan's edge is black; the picture is there, once a game has one)
                    CHECK(pixels[1] == 0xFF000000u || games == 1);
                    if (games && games != 3 && picture && kind == 0 && size.first >= 224) {
                        CHECK(std::count(pixels.begin(), pixels.end(), 0xFF0000FFu) > 5000);
                    }
                    CHECK(view.rows() >= 1);
                }
            }
        }
    }
    if (!failures) {
        std::puts("crt_view_test: all as it should be");
    }
    return failures ? 1 : 0;
}
