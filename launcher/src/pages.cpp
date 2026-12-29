// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "pages.h"

#include "i18n.h"
#include "ui.h"

#include <imgui.h>

namespace ui {

using recomp::Tr;
using recomp::i18n::TrFormat;

namespace {

constexpr float kHigh = 36.0f, kBetween = 8.0f, kSizes = 140.0f, kWords = 190.0f, kLine = kHigh + 10.0f;

float button_width(const char* label) {
    return text_size(Tr(label), Font::Semibold, size::kBody).x + px(40);  // (ui::button's own)
}

// The buttons' room with `most` numbers, each as wide as the widest
float numbers_width(size_t count, size_t most) {
    const float one = button_width(std::to_string(count).c_str());
    return static_cast<float>(std::min(count, most)) * (one + px(kBetween)) + button_width("Previous") + px(kBetween) + button_width("Next");
}

// (the words at the left and the sizes at the right on a line of their own where all of it does not fit one)
bool two_lines(size_t total, float width) {
    const size_t least = static_cast<size_t>(kPageSizes.front());
    return numbers_width((total + least - 1) / least, 5) + px(kWords) + px(kSizes) + px(32) > width;
}

}

float pages_height(size_t total, float width) {
    return !pages_needed(total) ? 0.0f : px(two_lines(total, width) ? kLine + kHigh : kHigh);
}

bool pages_row(const char* id, Pages& pages, size_t total, float width) {
    if (!pages_needed(total)) {
        return false;
    }
    ImGui::PushID(id);
    const Palette& p = palette();
    const auto [from, to] = pages.shown(total);
    const size_t count = pages.count(total);
    const bool two = two_lines(total, width);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float second = at.y + (two ? px(kLine) : 0.0f);

    const std::string words = TrFormat("{}–{} of {}", {std::to_string(from + 1), std::to_string(to), std::to_string(total)});
    const float line = text_size(words.c_str(), Font::Regular, size::kBody).y;
    ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + (px(kHigh) - line) / 2));
    text(words.c_str(), Font::Regular, size::kBody, p.secondary);
    static bool pad = false;  // (a gamepad in use, until the mouse moves)
    const ImGuiIO& io = ImGui::GetIO();
    const bool trigger = ImGui::IsKeyDown(ImGuiKey_GamepadR2) || ImGui::IsKeyDown(ImGuiKey_GamepadL2);
    pad = gamepad_in_use() || trigger || (pad && io.MouseDelta.x == 0.0f && io.MouseDelta.y == 0.0f);
    if (count > 1 && pad) {  // (what turns them)
        float x = at.x + text_size(words.c_str(), Font::Regular, size::kBody).x + px(12);
        for (const char* key : {"LT", "RT"}) {
            ImGui::SetCursorScreenPos(ImVec2(x, at.y + px((kHigh - 24.0f) / 2)));
            x += keycap(key) + px(4);
        }
    }

    size_t next = pages.page;
    if (count > 1) {
        const float room = two ? width : width - px(kWords) - px(kSizes) - px(32);
        size_t most = 9;
        while (most > 5 && numbers_width(count, most) > room) {
            most--;
        }
        const float across = numbers_width(count, most);
        const float number = button_width(std::to_string(count).c_str());
        ImVec2 pen(two ? at.x : std::max(at.x + px(kWords), at.x + (width - across) / 2), second);
        const float end = at.x + width - (two ? 0.0f : px(kSizes) + px(16));
        pen.x = std::max(at.x, std::min(pen.x, end - across));
        const auto one = [&](const char* label, Kind kind, float wide, bool enabled) {
            ImGui::SetCursorScreenPos(pen);
            pen.x += wide + px(kBetween);
            return button(label, kind, wide / scale(), enabled, kHigh);
        };
        // (the ring's place kept when the button it is on goes off, at the first page and the last)
        static ImGuiID was_on = 0;
        const ImGuiID previous_id = ImGui::GetID("Previous"), next_id = ImGui::GetID("Next");
        const bool lost = focus_shown() && was_on && ((pages.page == 0 && was_on == previous_id) || (pages.page + 1 == count && was_on == next_id));
        const ImGuiID now_on = ImGui::GetFocusID();
        if (one("Previous", Kind::Secondary, button_width("Previous"), pages.page > 0)) {
            next = pages.page - 1;
        }
        for (const int n : page_numbers(pages.page, count, most)) {
            if (n < 0) {
                const ImVec2 dots = text_size("…", Font::Regular, size::kBody);
                ImGui::SetCursorScreenPos(ImVec2(pen.x + (number - dots.x) / 2, pen.y + (px(kHigh) - dots.y) / 2));
                text("…", Font::Regular, size::kBody, p.secondary);
                pen.x += number + px(kBetween);
                continue;
            }
            const bool here = static_cast<size_t>(n) == pages.page;
            if (one(std::to_string(n + 1).c_str(), here ? Kind::Primary : Kind::Ghost, number, true)) {
                next = static_cast<size_t>(n);
            }
            if (here && lost) {
                focus_item();
            }
        }
        if (one("Next", Kind::Secondary, button_width("Next"), pages.page + 1 < count)) {
            next = pages.page + 1;
        }
        was_on = lost ? 0 : now_on == previous_id || now_on == next_id ? now_on : 0;
    }

    bool changed = false;
    std::vector<std::string> labels;
    int index = 0;
    for (size_t n = 0; n < kPageSizes.size(); n++) {
        labels.push_back(TrFormat("{} a page", {std::to_string(kPageSizes[n])}));
        index = kPageSizes[n] == pages.size ? static_cast<int>(n) : index;
    }
    ImGui::SetCursorScreenPos(ImVec2(at.x + width - px(kSizes), at.y));
    if (dropdown("##size", labels, index, kSizes)) {
        pages.resize(kPageSizes[static_cast<size_t>(index)]);
        next = pages.page;
        changed = true;
    }

    // LT and RT, from anywhere in the list
    if (!ImGui::GetIO().WantTextInput && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) {
        const int by = (ImGui::IsKeyPressed(ImGuiKey_GamepadR2, false) ? 1 : 0) - (ImGui::IsKeyPressed(ImGuiKey_GamepadL2, false) ? 1 : 0);
        if ((by > 0 && pages.page + 1 < count) || (by < 0 && pages.page > 0)) {
            next = by > 0 ? pages.page + 1 : pages.page - 1;
            pages.by_pad = true;
        }
    }
    if (next != pages.page || changed) {
        pages.page = next;
        request_frames(3);
    }
    ImGui::SetCursorScreenPos(at);
    ImGui::Dummy(ImVec2(width, pages_height(total, width)));
    ImGui::PopID();
    return changed;
}

}
