// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A long list shown a page at a time: "11–20 of 63", Previous, the pages' numbers, Next, and how many a page. Any list can use it:
//
//   ui::Pages pages;                                     // (kept with the list; pages.size from the settings, see page_size)
//   const auto [from, to] = pages.shown(list.size());    // the rows to draw: from ... to - 1
//   if (pages.turned()) { ui::focus_next_item(); }       // (by a gamepad's trigger: the new page's first row gets the ring)
//   ... the rows ...
//   if (ui::pages_row("##pages", pages, list.size(), width)) { save pages.size; }
//
// The row takes no room while everything fits on the smallest page. A gamepad's LT and RT turn the page from anywhere in the list
// (RB and LB are the launcher's own places).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace ui {

inline constexpr std::array<int, 4> kPageSizes = {10, 25, 50, 100};
// A page's size as a setting has it: the default for one that is none of them
inline int page_size(const std::string& setting) {
    const int size = std::atoi(setting.c_str());
    return std::find(kPageSizes.begin(), kPageSizes.end(), size) == kPageSizes.end() ? kPageSizes.front() : size;
}

struct Pages {
    size_t page = 0;  // (from 0)
    int size = kPageSizes.front();
    bool by_pad = false;

    size_t count(size_t total) const { return std::max<size_t>(1, (total + static_cast<size_t>(size) - 1) / static_cast<size_t>(size)); }
    // The rows on this page, the last one left when the list has become shorter
    std::pair<size_t, size_t> shown(size_t total) {
        page = std::min(page, count(total) - 1);
        const size_t from = page * static_cast<size_t>(size);
        return {from, std::min(total, from + static_cast<size_t>(size))};
    }
    // Another size: the page with the row that was first
    void resize(int to) {
        const size_t first = page * static_cast<size_t>(size);
        size = to;
        page = first / static_cast<size_t>(size);
    }
    // Whether a trigger has just turned the page (once)
    bool turned() { return std::exchange(by_pad, false); }
};

// The numbers to show, `most` at most (5 or more): the first, the last, this one and those round it; -1 where some are left out
inline std::vector<int> page_numbers(size_t page, size_t count, size_t most) {
    std::vector<int> out;
    if (count <= most) {
        for (size_t n = 0; n < count; n++) {
            out.push_back(static_cast<int>(n));
        }
        return out;
    }
    const size_t inner = most - 2;  // (between the first and the last, gaps among them)
    size_t from = page > inner / 2 ? page - inner / 2 : 1;
    from = std::clamp<size_t>(from, 1, count - 1 - inner);
    out.push_back(0);
    for (size_t n = from; n < from + inner; n++) {
        const bool gap = (n == from && from > 1) || (n + 1 == from + inner && n + 2 < count);
        out.push_back(gap ? -1 : static_cast<int>(n));
    }
    out.push_back(static_cast<int>(count) - 1);
    return out;
}

inline bool pages_needed(size_t total) { return total > static_cast<size_t>(kPageSizes.front()); }
// How tall the row is in `width` (0: not needed), for a list that keeps it below its scrolling part
float pages_height(size_t total, float width);
// The row, at the cursor, `width` across (pixels). True when the size was changed (to be kept)
bool pages_row(const char* id, Pages& pages, size_t total, float width);

}
