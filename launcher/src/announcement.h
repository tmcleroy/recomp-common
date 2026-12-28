// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <string>

namespace ui {

// A redraw is silent. Moving to another item with the same words, or changing a value, is not.
struct Announcement {
    unsigned id = 0;
    std::string words;

    bool changed(unsigned next, const std::string& text) {
        if (id == next && words == text) return false;
        id = next;
        words = text;
        return id != 0 && !words.empty();
    }
};

}  // namespace ui
