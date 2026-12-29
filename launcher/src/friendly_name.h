// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// A friendly name for a new online player, so they are in the waiting room and their matches are listed from the first
// time they open the Online page: an adjective, an animal and a number ("Brave Otter 27"). Nothing of the player's
// own (no account, computer or real name); they change it when they like. English words, as a name is the same for all.
#pragma once

#include <cstdint>
#include <random>
#include <string>

namespace launcher {

inline std::string friendly_name(uint64_t seed) {
    static const char* const kAdjectives[] = {"Brave",  "Calm",   "Clever", "Swift", "Lucky", "Bold",  "Quick", "Jolly",
                                              "Mighty", "Sunny",  "Happy",  "Noble", "Rapid", "Keen",  "Cosmic", "Fuzzy",
                                              "Witty",  "Steady", "Plucky", "Zesty", "Snappy", "Daring", "Merry", "Nimble"};
    static const char* const kAnimals[] = {"Otter", "Falcon", "Panda",  "Tiger",  "Fox",   "Owl",    "Badger", "Koala",
                                           "Lynx",  "Heron",  "Gecko",  "Bison",  "Moose", "Raven",  "Shark",  "Yak",
                                           "Puffin", "Beaver", "Cobra", "Walrus", "Dingo", "Lemur",  "Mantis", "Wombat"};
    std::mt19937_64 random(seed);
    const auto pick = [&](size_t count) { return static_cast<size_t>(random() % count); };
    std::string name = kAdjectives[pick(sizeof(kAdjectives) / sizeof(*kAdjectives))];
    name += ' ';
    name += kAnimals[pick(sizeof(kAnimals) / sizeof(*kAnimals))];
    name += ' ';
    name += std::to_string(10 + pick(90));
    return name;
}

}  // namespace launcher
