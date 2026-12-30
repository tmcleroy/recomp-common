// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "flags.h"

#include "countries.h"
#include "embedded.h"
#include "ui.h"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <tuple>
#include <vector>

namespace launcher::flags {

int find(std::string_view code) {
    if (code.size() != 2) {
        return -1;
    }
    char upper[3] = {static_cast<char>(code[0] & ~0x20), static_cast<char>(code[1] & ~0x20), 0};
    for (int n = 0; n < kFlagCount; n++) {
        if (kCountryFlags[n].code[0] == upper[0] && kCountryFlags[n].code[1] == upper[1]) {
            return n;
        }
    }
    return -1;
}

std::string known(std::string_view code) {
    const int n = find(code);
    return n < 0 ? std::string() : std::string(kCountryFlags[n].code);
}

namespace {

// The flags' picture, read the first time one is drawn (nullptr: none to be had)
SDL_Surface* picture() {
    static SDL_Surface* made = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
#if SDL_VERSION_ATLEAST(3, 4, 0)
        const std::string_view png = blob("flags");
        SDL_Surface* surface = png.empty() ? nullptr : SDL_LoadPNG_IO(SDL_IOFromConstMem(png.data(), png.size()), true);
        if (surface) {
            made = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
            SDL_DestroySurface(surface);
        }
#endif
    }
    return made;
}

// Light, not the numbers of a picture, is what is to be averaged: a red and a white stripe would come out too dark
float light(int value) {
    static const std::array<float, 256> table = [] {
        std::array<float, 256> all{};
        for (int i = 0; i < 256; i++) {
            all[static_cast<size_t>(i)] = std::pow(static_cast<float>(i) / 255.0f, 2.2f);
        }
        return all;
    }();
    return table[static_cast<size_t>(value)];
}

// One flag at exactly the size it is drawn, each pixel the mean of all it covers: the renderer's own scaling looks at four
// points only, and so loses thin stripes
SDL_Texture* made_for(SDL_Renderer* renderer, int n, int wide, int high) {
    static std::map<std::tuple<int, int, int>, SDL_Texture*> all;
    SDL_Texture*& one = all[{n, wide, high}];
    SDL_Surface* from = one ? nullptr : picture();
    if (!from || from->w < (n % kFlagsAcross + 1) * kFlagWidth || from->h < (n / kFlagsAcross + 1) * kFlagHeight) {
        return one;
    }
    const unsigned char* corner = static_cast<const unsigned char*>(from->pixels) + (n / kFlagsAcross) * kFlagHeight * from->pitch + (n % kFlagsAcross) * kFlagWidth * 4;
    std::vector<unsigned char> pixels(static_cast<size_t>(wide) * static_cast<size_t>(high) * 4);
    const float across = static_cast<float>(kFlagWidth) / static_cast<float>(wide), down = static_cast<float>(kFlagHeight) / static_cast<float>(high);
    for (int y = 0; y < high; y++) {
        const float top = static_cast<float>(y) * down, bottom = std::min(top + down, static_cast<float>(kFlagHeight));
        for (int x = 0; x < wide; x++) {
            const float left = static_cast<float>(x) * across, right = std::min(left + across, static_cast<float>(kFlagWidth));
            float sum[3] = {}, whole = 0;
            for (int v = static_cast<int>(top); static_cast<float>(v) < bottom; v++) {
                const float tall = std::min(bottom, static_cast<float>(v + 1)) - std::max(top, static_cast<float>(v));
                for (int h = static_cast<int>(left); static_cast<float>(h) < right; h++) {
                    const float part = tall * (std::min(right, static_cast<float>(h + 1)) - std::max(left, static_cast<float>(h)));
                    const unsigned char* pixel = corner + v * from->pitch + h * 4;
                    for (int k = 0; k < 3; k++) {
                        sum[k] += part * light(pixel[k]);
                    }
                    whole += part;
                }
            }
            unsigned char* to = &pixels[(static_cast<size_t>(y) * static_cast<size_t>(wide) + static_cast<size_t>(x)) * 4];
            for (int k = 0; k < 3; k++) {
                to[k] = static_cast<unsigned char>(std::lround(255.0f * std::pow(std::min(1.0f, sum[k] / whole), 1 / 2.2f)));
            }
            to[3] = 255;
        }
    }
    if (SDL_Surface* small = SDL_CreateSurfaceFrom(wide, high, SDL_PIXELFORMAT_RGBA32, pixels.data(), wide * 4)) {
        one = SDL_CreateTextureFromSurface(renderer, small);
        SDL_DestroySurface(small);
    }
    return one;
}

}  // namespace

bool draw(SDL_Renderer* renderer, std::string_view code, float height) {
    const int n = find(code);
    if (n < 0 || !renderer) {
        return false;
    }
    const float h = std::max(1.0f, std::round(ui::px(height))), w = std::max(1.0f, std::round(h * kFlagWidth / kFlagHeight));
    const ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
    SDL_Texture* flag = made_for(renderer, n, static_cast<int>(std::lround(w * std::max(1.0f, scale.x))), static_cast<int>(std::lround(h * std::max(1.0f, scale.y))));
    if (!flag) {
        return false;
    }
    // (on whole pixels, or it is scaled once more)
    const ImVec2 cursor = ImGui::GetCursorScreenPos(), at(std::round(cursor.x), std::round(cursor.y));
    ImDrawList* list = ImGui::GetWindowDrawList();
    list->AddImage(ImTextureRef(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(flag))), at, ImVec2(at.x + w, at.y + h));
    list->AddRect(at, ImVec2(at.x + w, at.y + h), IM_COL32(0, 0, 0, 60));  // (a white flag's edge on a light page)
    ImGui::Dummy(ImVec2(w, h));
    return true;
}

} // namespace launcher::flags
