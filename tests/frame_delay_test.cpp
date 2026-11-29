// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// The frame delay on the board's clock (frame_delay.h), on made-up screens and frames: no clock, no window.
#include "../src/frame_delay.h"

#include <cstdio>
#include <cstdlib>
#include <vector>

using recomp::FrameDelay;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                                    \
            exit(1);                                                                                                   \
        }                                                                                                              \
    } while (0)

namespace {
    constexpr double kBoard = 1e9 / 59.637405; // (a CPS-2 board's frame)

    // The first refresh at or after `at` of a screen refreshing every `period` from `first`
    uint64_t Up(uint64_t at, uint64_t first, double period) {
        return FrameDelay::FirstAtOrAfter(at, first, period);
    }

    struct Run {
        double delayed = 0, plain = 0; // (the average time from a frame's start, its controls read, to its refresh)
        double latest = 0;             // (the most a frame started after it was due)
        int frames = 0, sameRefresh = 0, distinct = 0;
        uint64_t firstDue = 0, lastDue = 0, firstStart = 0, lastStart = 0;
    };

    // `count` frames on the board's clock, each `work` long (and `spike` once in a while), shown on a screen of
    // `hertz`; the same frames with no delay beside them
    Run Simulate(double hertz, double work, int count, double spike = 0) {
        const double period = 1e9 / hertz;
        const uint64_t first = 1000000123; // (the screen's refreshes, from some time)
        FrameDelay delay;
        Run run;
        uint64_t due = 2000000000, handed = 0, plainHanded = 0, lastUp = 0;
        for (int n = 0; n < count; n++) {
            due += static_cast<uint64_t>(kBoard);
            const double thisWork = spike > 0 && n % 997 == 500 ? spike : work;
            const uint64_t start = delay.Start(due, handed, first, period, kBoard);
            CHECK(start >= due);
            handed = start + static_cast<uint64_t>(thisWork);
            const uint64_t up = delay.Handed(handed, first, period);
            CHECK(up >= handed);
            // (the same frame with no delay: started when due, shown at the first refresh after its work)
            const uint64_t plainStart = std::max(due, plainHanded);
            plainHanded = plainStart + static_cast<uint64_t>(thisWork);
            const uint64_t plainUp = Up(plainHanded, first, period);
            if (n >= 120) { // (its work learned)
                run.frames++;
                run.delayed += static_cast<double>(up - start);
                run.plain += static_cast<double>(plainUp - plainStart);
                run.latest = std::max(run.latest, static_cast<double>(start - due));
                run.sameRefresh += up == plainUp;
                run.distinct += up > lastUp;
                if (!run.firstDue) {
                    run.firstDue = due;
                    run.firstStart = start;
                }
                run.lastDue = due;
                run.lastStart = start;
            }
            lastUp = up;
        }
        run.delayed /= run.frames;
        run.plain /= run.frames;
        return run;
    }
} // namespace

int main() {
    // A 60 Hz screen: every frame goes up at the refresh it would without the delay, one frame a refresh, its controls
    // read near the end of the wait instead of its start; the board's rate kept (each frame started within a refresh
    // of when it was due)
    for (const double hertz : {60.0, 59.94, 75.0, 120.0, 144.0, 165.0, 240.0}) {
        const Run run = Simulate(hertz, 3e6, 6000);
        const double period = 1e9 / hertz;
        printf("frame_delay_test: %.2f Hz: controls to refresh %.1f ms (without the delay %.1f ms), latest start %.1f ms\n", hertz,
               run.delayed / 1e6, run.plain / 1e6, run.latest / 1e6);
        CHECK(run.sameRefresh == run.frames);
        CHECK(run.distinct == run.frames);
        CHECK(run.latest < period);
        if (3e6 + FrameDelay::kLeastMargin < period * 0.9) {
            CHECK(run.delayed <= 3e6 + FrameDelay::kLeastMargin + 1e5);
            CHECK(run.delayed < run.plain);
        } else {
            CHECK(run.latest == 0); // (no room for it: as it was)
        }
        // (the board's speed: the frames' starts as far apart over the run as their due times)
        const double span = static_cast<double>(run.lastStart - run.firstStart), dueSpan = static_cast<double>(run.lastDue - run.firstDue);
        CHECK(span > dueSpan - period && span < dueSpan + period);
    }
    // At 60 Hz the wait taken out is most of half a refresh
    {
        const Run run = Simulate(60.0, 3e6, 6000);
        CHECK(run.plain - run.delayed > 5e6);
    }
    // A frame held up now and then: missed refreshes, a wider margin; still never before due, never two a refresh
    {
        const Run run = Simulate(60.0, 3e6, 6000, 12e6);
        CHECK(run.distinct == run.frames);
    }
    {
        FrameDelay delay;
        const double period = 1e9 / 60;
        uint64_t due = 1000000000, handed = 0;
        for (int n = 0; n < 200; n++) {
            due += static_cast<uint64_t>(kBoard);
            const uint64_t start = delay.Start(due, handed, 0, period, kBoard);
            handed = start + (n == 150 ? 14000000u : 3000000u);
            delay.Handed(handed, 0, period);
        }
        CHECK(delay.TakeMissed() == 1);
        CHECK(delay.Margin() > FrameDelay::kLeastMargin);
    }
    // No delay: the refreshes not known, a screen as slow as the board or slower (or one following the board's frames,
    // a variable refresh screen's), or work that leaves no room
    for (const double hertz : {0.0, 50.0, 59.637405, 59.7}) {
        FrameDelay delay;
        uint64_t due = 1000000000, handed = 0;
        for (int n = 0; n < 300; n++) {
            due += static_cast<uint64_t>(kBoard);
            const uint64_t start = delay.Start(due, handed, 0, hertz > 0 ? 1e9 / hertz : 0, kBoard);
            CHECK(start == std::max(due, handed));
            handed = start + 3000000;
            delay.Handed(handed, 0, hertz > 0 ? 1e9 / hertz : 0);
        }
    }
    {
        const Run run = Simulate(144.0, 6.5e6, 600); // (work longer than nine tenths of a 144 Hz refresh)
        CHECK(run.latest == 0);
    }
    // Behind (the port late for a frame): starts at once, the refresh after its work from then
    {
        FrameDelay delay;
        const double period = 1e9 / 60;
        const uint64_t start = delay.Start(1000000000, 1050000000, 7, period, kBoard);
        CHECK(start >= 1050000000 && start < 1050000000 + static_cast<uint64_t>(period));
    }
    // The first refresh at or after a time, on either side of the one given
    CHECK(FrameDelay::FirstAtOrAfter(100, 100, 10) == 100);
    CHECK(FrameDelay::FirstAtOrAfter(101, 100, 10) == 110);
    CHECK(FrameDelay::FirstAtOrAfter(95, 100, 10) == 100);
    CHECK(FrameDelay::FirstAtOrAfter(85, 100, 10) == 90);
    puts("frame_delay_test: all as it should be");
    return 0;
}
