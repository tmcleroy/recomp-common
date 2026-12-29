// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// The Online page's last card, Online settings (included at the end of app.cpp): every setting about playing online in
// one place, in this order: who you are (name, country, side), how your matches play (input delay, spectators, unlisted,
// arcade while waiting, invitations), what a match shows (ping, input delay, stats, names, spectators), then the lists'
// refresh, IP addresses and blocked players. The match's features (`match_rows`, the collection's online_features) come
// in among the launcher's own rows, by name; any the order doesn't know come after them.

void App::online_settings_card(float width, const std::vector<size_t>& playable, const std::vector<FeatureRow>& match_rows) {
    const ui::Palette& p = ui::palette();
    ui::gap(24);
    layout::label("ONLINE SETTINGS");
    Card card(width);
    bool first = true;
    const auto line = [&] {
        if (!first) {
            inset_separator(width);
        }
        first = false;
    };
    const auto set_feature = [&](const FeatureRow& feature, int value) { set_shared(feature.index, value); };
    const auto offered = [&](const FeatureRow& feature) {
        const auto& [which, index] = shared_[feature.index].where[0];
        return recomp::MenuChoices(slots_[which]->settings, slots_[which]->features[index]);
    };
    const auto set_offered = [&](const FeatureRow& feature, const std::vector<bool>& to) {
        for (const auto& [which, index] : shared_[feature.index].where) {
            set_menu_choices(*slots_[which], index, to);
        }
    };
    std::vector<bool> shown(match_rows.size(), false);
    const auto feature = [&](const char* name) {
        for (size_t n = 0; n < match_rows.size(); n++) {
            if (!shown[n] && match_rows[n].info->name == name) {
                shown[n] = true;
                line();
                feature_row(width, match_rows[n], set_feature, offered, set_offered);
            }
        }
    };

    // Your name: the one the launcher picked stands out until the player changes it
    {
        line();
        const bool picked = prefs_.get("online", "name_auto") == "1";
        row(width, picked ? "Pick your name" : "Your name", "Others see this name.", 190.0f, 36.0f, [&] {
            if (name_wanted_) {
                name_wanted_ = false;
                ImGui::SetKeyboardFocusHere();  // (scrolled to, too)
                ui::request_frames(3);
            }
            if (ui::text_field("##online_name", online_name_, sizeof(online_name_), "Your name", 190.0f)) {
                prefs_.set("online", "name", online_name_);
                prefs_.set("online", "name_auto", "0");
                prefs_.save();
                room_at_ = 0;  // (the waiting room told at once)
            }
            if (picked) {
                const ImVec2 pad(px(8), px(6));  // (around the field's whole pill: the item is its text)
                ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin() - pad, ImGui::GetItemRectMax() + pad, p.accent, px(18), px(2));
            }
        });
    }
    if (collection_->room) {
        country_row(width);
    }
    feature("online_side");

    // How the matches you host play (the first game's Online: they're the same for every game of the collection)
    const launcher::Online* online = playable.empty() ? nullptr : &slots_[playable[0]]->about->online;
    if (online) {
        arcade_row(width, *online, first);
        first = false;
    }
    feature("online_unlisted");
    if (collection_->room) {
        line();
        const bool invitable = prefs_.get("online", "invitable") != "0";
        row(width, "Let others invite me", "From the waiting room, while this page is open.", 42.0f, 24.0f, [&] {
            if (ui::toggle("##online_invitable", invitable)) {
                prefs_.set("online", "invitable", invitable ? "0" : "1");
                prefs_.save();
                room_at_ = 0;
            }
        });
    }

    // What a match shows on the screen
    for (const char* name : {"online_ping", "online_delay", "online_stats", "online_hide_names", "online_hide_spectators"}) {
        feature(name);
    }
    for (size_t n = 0; n < match_rows.size(); n++) {
        if (!shown[n]) {
            line();
            feature_row(width, match_rows[n], set_feature, offered, set_offered);
        }
    }

    // The lists, addresses, and those blocked
    {
        line();
        static const char* const kEvery[] = {"0", "3", "5", "10"};
        std::vector<std::string> names = {Tr("Off"), TrFormat("{} seconds", {"3"}), TrFormat("{} seconds", {"5"}), TrFormat("{} seconds", {"10"})};
        const int refresh = online_refresh();
        int index = refresh == 0 ? 0 : refresh == 5 ? 2 : refresh == 10 ? 3 : 1;
        row(width, "Refresh the lists", "Off: only when you press Refresh.", 190.0f, 36.0f, [&] {
            if (ui::dropdown("##online_refresh", names, index, 190.0f)) {
                prefs_.set("online", "refresh", kEvery[index]);
                prefs_.save();
            }
        });
    }
    addresses_row(width, first);
    const std::string blocked = prefs_.get("online", "blocked");
    if (collection_->room && !blocked.empty()) {
        line();
        const size_t count = static_cast<size_t>(std::count(blocked.begin(), blocked.end(), ',')) + 1;
        const std::string title = count == 1 ? Tr("1 player blocked") : TrFormat("{} players blocked", {std::to_string(count)});
        row(width, title.c_str(), "You see nothing of a player you've blocked, nor they of you.", 130.0f, 36.0f, [&] {
            if (ui::button("Unblock all", Kind::Secondary, 130.0f)) {
                prefs_.set("online", "blocked", "");
                prefs_.save();
                room_at_ = 0;
            }
        });
    }
    card.end();
}
