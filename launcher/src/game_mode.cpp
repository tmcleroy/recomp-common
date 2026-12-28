// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "game_mode.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <fstream>

#include "ui.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace launcher {

std::vector<Place> drives() {
#ifdef _WIN32
    std::vector<Place> found;
    const DWORD there = GetLogicalDrives();
    for (int n = 0; n < 26; n++) {
        if (there & (1u << n)) {
            const std::string name = std::string(1, static_cast<char>('A' + n)) + ":\\";
            found.push_back({name, std::filesystem::u8path(name)});
        }
    }
    return found;
#elif defined(__APPLE__)
    std::vector<Place> found;
    std::error_code error;
    for (std::filesystem::directory_iterator each("/Volumes", error), end; !error && each != end; each.increment(error)) {
        std::error_code link;
        if (!each->is_symlink(link)) {  // (the Mac's own disk)
            found.push_back({each->path().filename().u8string(), each->path()});
        }
    }
    return found;
#else
    std::ifstream in("/proc/mounts");
    std::stringstream text;
    text << in.rdbuf();
    return drives_in(text.str());
#endif
}

std::string take_message(const std::filesystem::path& folder) {
    const std::filesystem::path file = message_file(folder);
    std::stringstream text;
    {
        std::ifstream in(file, std::ios::binary);
        if (!in) {
            return std::string();
        }
        text << in.rdbuf();
    }
    std::error_code error;
    std::filesystem::remove(file, error);
    return text.str();
}

namespace {
std::string g_outside;  // (the address to say, until it is closed)
bool g_outside_open = false;
}  // namespace

bool open_outside(const std::string& url) {
    if (!game_mode()) {
        return SDL_OpenURL(url.c_str());
    }
    g_outside = url;
    g_outside_open = true;
    ui::request_frames(3);
    return true;
}

void outside_popup(int back) {
    if (g_outside_open) {
        ImGui::OpenPopup("##outside");
    }
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float width = std::min(ui::px(560), viewport->Size.x - ui::px(48)), inner = width - ui::px(36);
    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(width, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(ui::px(18), ui::px(18)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, ui::px(14));
    if (ImGui::BeginPopupModal("##outside", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings)) {
        const ui::Palette& p = ui::palette();
        ui::text(g_outside.rfind("file://", 0) == 0 ? "Open this in Desktop Mode" : "Open this on another device", ui::Font::Semibold, 17.0f, p.text);
        ui::gap(8);
        ui::text(shown_address(g_outside).c_str(), ui::Font::Regular, ui::size::kBody, p.secondary, inner);
        ui::gap(14);
        const bool close = ui::button("Close##outside", ui::Kind::Primary, 110.0f);
        if (g_outside_open) {
            ui::focus_item();
        }
        // (not by the press that opened it)
        if (close || (!g_outside_open && (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(static_cast<ImGuiKey>(back), false)))) {
            ImGui::CloseCurrentPopup();
        }
        g_outside_open = false;
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
}

}  // namespace launcher
