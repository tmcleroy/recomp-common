// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// (Card, row and inset_separator are from the launcher of wiiparty-recomp by arelkair, GPL-3.0-or-later:
// https://github.com/arelkair/wiiparty-recomp, launcher/src/layout.h; see THIRD_PARTY_NOTICES.md.)
//
// What the launcher's pages are built from: a heading, cards, and rows in them. A port's own pages
// (launcher.h: Description::pages) use the same, so that they look like the launcher's.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <string>
#include <vector>

#include "i18n.h"
#include "ui.h"

namespace layout {

// (a page's cards and words are no wider than this)
constexpr float kContentMaxWidth = 720.0f;
inline float content_max() {
    return ui::skin() ? ui::skin()->column : kContentMaxWidth;
}

// The headings over a page's cards, as last drawn, for a front end (ui::Skin) that lists them beside it. `wanted`: one to go to,
// when it is drawn next (the ring too, when it is shown)
struct Section {
    std::string name;
    float y;
};
struct Sections {
    std::vector<Section> all;
    std::string wanted;
    bool on_the_way = false;  // (... has been scrolled to)
    std::string untitled;  // (one not to draw: the page it is on is called that)
    float scroll = 0;   // (how far down the page is)
    bool end = false;   // (at its end, and it has more than fits)
};
inline Sections& sections() {
    static Sections one;
    return one;
}
// "ROM SET" as "ROM set": those words are written in capitals here, and looked up so in the player's language
inline std::string sentence(const std::string& capitals) {
    std::string out, word;
    const auto put = [&] {
        word = word == "ROMS" ? "ROMs" : word;
        static const char* const kKept[] = {"ROM", "ROMs", "LAN", "TV", "CRT", "CPU", "BIOS", "VS", "NAOMI", "ZN", "ST-V", "3D", "HUD", "DIP", "FPS"};
        if (std::none_of(std::begin(kKept), std::end(kKept), [&](const char* one) { return word == one; })) {
            for (size_t i = 0; i < word.size(); i++) {
                const unsigned char c = static_cast<unsigned char>(word[i]);
                const bool second = i > 0 && static_cast<unsigned char>(word[i - 1]) == 0xC3;  // (À to Þ, as UTF-8)
                const bool first = out.empty() && i <= (second ? 1u : 0u);
                if (!first && c < 0x80) {
                    word[i] = static_cast<char>(std::tolower(c));
                } else if (!first && second && c >= 0x80 && c <= 0x9E && c != 0x97) {
                    word[i] = static_cast<char>(c + 0x20);
                }
            }
        }
        out += word;
        word.clear();
    };
    for (char c : capitals) {
        if (c == ' ') {
            put();
            out += c;
        } else {
            word += c;
        }
    }
    put();
    return out;
}
// A heading as section() shows it
inline std::string shown_as(const char* text, const char* name = nullptr) {
    const char* said = recomp::Tr(text);
    return name && std::string(said) == text ? recomp::Tr(name) : sentence(said);
}
// The heading over a card: small capitals, or (with a skin) larger and listed. `name`: it as it is, when it isn't in capitals only
inline void section(const char* text, ImU32 color = 0, const char* name = nullptr) {
    const ui::Palette& p = ui::palette();
    if (!ui::skin()) {
        ui::text(text, ui::Font::Semibold, ui::size::kDetail, color ? color : p.secondary);
        return;
    }
    Sections& those = sections();
    const std::string shown = shown_as(text, name);
    const float y = ImGui::GetCursorPosY();
    those.all.push_back({shown, y});
    if (those.wanted == shown) {
        const float to = std::clamp(y - ui::px(14), 0.0f, ImGui::GetScrollMaxY());
        if (!those.on_the_way && std::fabs(ImGui::GetScrollY() - to) > 1.0f) {
            those.on_the_way = true;  // (the ring once it is there: until then what is in view is something else)
            ImGui::SetScrollY(to);
        } else {
            those.wanted.clear();
            those.on_the_way = false;
            if (ui::focus_shown()) {
                ui::focus_next_item();
            }
        }
        ui::request_frames(3);
    }
    if (shown != those.untitled) {
        ui::text(shown.c_str(), ui::Font::Semibold, 17.0f, color ? color : p.text);
    }
}

// A rounded panel behind its contents.
class Card {
public:
    // `highlight`: one worth the player's attention now (an invitation, a match to join, a new version): tinted with
    // the accent and edged with it
    explicit Card(float width, bool highlight = false)
        : list_(ImGui::GetWindowDrawList()), start_(ImGui::GetCursorScreenPos()), width_(width), highlight_(highlight) {
        list_->ChannelsSplit(2);
        list_->ChannelsSetCurrent(1);
    }
    void end() {
        const ui::Palette& p = ui::palette();
        ImVec2 end(start_.x + width_, ImGui::GetCursorScreenPos().y);
        list_->ChannelsSetCurrent(0);
        list_->AddRectFilled(start_, end, p.surface, ui::px(14));
        if (highlight_) {
            list_->AddRectFilled(start_, end, p.accent_soft, ui::px(14));
            list_->AddRect(start_, end, p.accent, ui::px(14), std::max(1.0f, ui::px(1.5f)));
        }
        list_->ChannelsMerge();
    }

private:
    ImDrawList* list_;
    ImVec2 start_;
    float width_;
    bool highlight_;
};

// A card row: label and detail on the left, a control on the right. In a narrow window, where the words would have
// too little room beside the control, the control goes under them. `dim`: its words greyed (a row that can't be used
// yet: a game that isn't there, say)
// ... `more`: drawn under the detail, given the width the words have (a list of the row's own, say)
template <typename Control, typename More>
void row_more(float width, const char* label, const char* detail, float control_width, float control_height, Control control, More more,
              bool dim = false) {
    using ui::px;
    const ui::Palette& p = ui::palette();
    ImVec2 top = ImGui::GetCursorScreenPos();
    float pad = px(18);
    // (with a skin, a name alone has as much over and under it as its control needs)
    const float above = ui::skin() && !(detail && *detail) ? std::max(px(14), std::round((px(control_height + 18) - px(ui::size::kBody * ui::skin()->em * 1.2f)) / 2)) : px(14);
    ImGui::SetCursorScreenPos(top + ImVec2(pad, above));
    ImGui::BeginGroup();
    float text_width = width - pad * 2 - px(control_width) - px(24);
    bool under = text_width < px(230);
    if (under) {
        text_width = width - pad * 2;
    }
    ui::text(label, ui::Font::Medium, ui::size::kBody, dim ? p.tertiary : p.text, text_width);
    if (detail && *detail) {
        ui::gap(3);
        ui::text(detail, ui::Font::Regular, ui::size::kDetail, dim ? p.tertiary : p.secondary, text_width);
    }
    more(text_width);
    ImGui::EndGroup();
    float bottom = ImGui::GetItemRectMax().y + above;
    if (under) {
        ImGui::SetCursorScreenPos(ImVec2(top.x + pad, bottom - px(2)));
        control();
        bottom += px(control_height) + px(12);
    } else {
        float height = bottom - top.y;
        ImGui::SetCursorScreenPos(ImVec2(top.x + width - pad - px(control_width), top.y + std::round((height - px(control_height)) * 0.5f)));
        control();
    }
    ImGui::SetCursorScreenPos(ImVec2(top.x, bottom));
    ImGui::Dummy(ImVec2(width, 0));
}

template <typename Control>
void row(float width, const char* label, const char* detail, float control_width, float control_height, Control control, bool dim = false) {
    row_more(width, label, detail, control_width, control_height, control, [](float) {}, dim);
}

inline void inset_separator(float width) {
    using ui::px;
    ImVec2 at = ImGui::GetCursorScreenPos();
    float thickness = std::max(1.0f, std::floor(ui::scale()));
    ImGui::GetWindowDrawList()->AddRectFilled(at + ImVec2(px(18), 0), at + ImVec2(width - px(18), thickness), ui::palette().separator);
    ImGui::Dummy(ImVec2(width, thickness));
}

// A page's title and the lines under it.
inline void heading(const char* title, const char* intro, float width) {
    const ui::Palette& p = ui::palette();
    ui::text(title, ui::Font::Semibold, ui::size::kHeading, p.text);
    if (intro) {
        ui::gap(8);
        ui::text(intro, ui::Font::Regular, ui::size::kLead, p.secondary, std::min(width, ui::px(620)));
    }
    ui::gap(26);
}

// The small capitals over a card.
inline void label(const char* text) {
    section(text);
    ui::gap(10);
}

}  // namespace layout
