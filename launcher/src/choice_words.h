// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A setting's description that goes through its choices one by one ("How it is drawn. GPU: by the graphics chip.
// Software: by the processor.") cut to what is said before them and the words of the one chosen. One that does not is
// returned whole.

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace launcher {

inline std::string choice_words(const std::string& description, const std::vector<std::string>& choices, int chosen) {
    // (a name as it is compared: small letters, nothing in brackets)
    const auto plain = [](const std::string& text) {
        std::string out;
        int inside = 0;
        for (const char c : text) {
            inside += c == '(' ? 1 : 0;
            if (!inside) {
                out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            inside -= c == ')' && inside ? 1 : 0;
        }
        while (!out.empty() && out.back() == ' ') {
            out.pop_back();
        }
        return out.substr(std::min(out.find_first_not_of(' '), out.size()));
    };
    std::vector<std::string> names;
    for (const std::string& one : choices) {
        names.push_back(plain(one));
    }
    std::string before, own;
    size_t labels = 0;
    bool any = false, its = false;
    for (size_t at = 0; at < description.size();) {
        size_t end = at;
        int inside = 0;
        for (; end < description.size(); end++) {
            inside += description[end] == '(' ? 1 : description[end] == ')' ? -1 : 0;
            if (inside <= 0 && description[end] == '.' && (end + 1 == description.size() || description[end + 1] == ' ')) {
                break;
            }
        }
        const std::string sentence = description.substr(at, end + 1 - at);
        at = std::min(description.find_first_not_of(' ', end + 1), description.size());
        // Its label, "CRT Lottes and CRT Guest: ...": the choices it is about
        const size_t colon = sentence.find(": ");
        bool label = false, mine = false;
        if (colon != std::string::npos && colon < 70) {
            std::string part = plain(sentence.substr(0, colon));
            for (size_t cut; (cut = part.find(" and ")) != std::string::npos;) {
                part.replace(cut, 5, ", ");
            }
            for (size_t from = 0; from <= part.size();) {
                const size_t to = std::min(part.find(", ", from), part.size());
                const std::string name = part.substr(from, to - from);
                for (size_t n = 0; n < names.size() && !name.empty(); n++) {
                    if (names[n].compare(0, name.size(), name) == 0 &&
                        (names[n].size() == name.size() || !std::isalnum(static_cast<unsigned char>(names[n][name.size()])))) {
                        label = true;
                        mine = mine || static_cast<int>(n) == chosen;
                    }
                }
                from = to + 2;
            }
        }
        if (label) {
            any = true;
            its = mine;
            labels++;
        }
        std::string& to = any ? own : before;
        if (!any || its) {
            to += (to.empty() ? "" : " ") + sentence;
        }
    }
    if (labels < 2) {
        return description;
    }
    return before + (before.empty() || own.empty() ? "" : " ") + own;
}

}  // namespace launcher
