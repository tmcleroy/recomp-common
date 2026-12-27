// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "jpeg_to_png.h"

#include "put_in_place.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <vector>

// (stb_image's JPEG reader alone: the PNGs are SDL's)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "stb_image.h"

namespace launcher {

namespace {

// A JPEG's pixels as a surface of its own (nullptr: not one that could be read)
SDL_Surface* load_jpeg(const std::filesystem::path& from) {
    std::ifstream in(from, std::ios::binary);
    const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    int w = 0, h = 0, channels = 0;
    stbi_uc* pixels = bytes.empty() ? nullptr : stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &w, &h, &channels, 4);
    if (!pixels) {
        return nullptr;
    }
    SDL_Surface* around = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, pixels, w * 4);
    SDL_Surface* surface = around ? SDL_DuplicateSurface(around) : nullptr;
    SDL_DestroySurface(around);
    stbi_image_free(pixels);
    return surface;
}

// `surface` kept as `to` (and freed)
bool keep_png(SDL_Surface* surface, const std::filesystem::path& to, std::string& error) {
    const auto name = to.u8string();  // (UTF-8, as SDL takes paths)
    const bool saved = SDL_SavePNG(surface, reinterpret_cast<const char*>(name.c_str()));
    if (!saved) {
        error = std::string("it could not be kept: ") + SDL_GetError();
    }
    SDL_DestroySurface(surface);
    return saved;
}

}  // namespace

bool jpeg_to_png(const std::filesystem::path& from, const std::filesystem::path& to, std::string& error) {
    SDL_Surface* surface = load_jpeg(from);
    if (!surface) {
        error = "not a picture that could be read";
        return false;
    }
    return keep_png(surface, to, error);
}

bool picture_to_png(const std::filesystem::path& from, const std::filesystem::path& to, std::string& error) {
    const auto name = from.u8string();
    SDL_Surface* surface = SDL_LoadPNG(reinterpret_cast<const char*>(name.c_str()));
    surface = surface ? surface : load_jpeg(from);
    if (!surface) {
        error = "not a PNG or JPEG";
        return false;
    }
    constexpr int kLongest = 1600;
    if (const int longest = std::max(surface->w, surface->h); longest > kLongest) {
        SDL_Surface* full = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(surface);
        // (halved while it is more than twice too large, so that no pixel is skipped)
        while (full && std::max(full->w, full->h) > kLongest) {
            const int now = std::max(full->w, full->h);
            const double by = std::max(0.5, static_cast<double>(kLongest) / now);
            SDL_Surface* less = SDL_ScaleSurface(full, std::max(1, static_cast<int>(full->w * by)), std::max(1, static_cast<int>(full->h * by)), SDL_SCALEMODE_LINEAR);
            SDL_DestroySurface(full);
            full = less;
        }
        surface = full;
    }
    if (!surface) {
        error = SDL_GetError();
        return false;
    }
    std::error_code fs_error;
    std::filesystem::create_directories(to.parent_path(), fs_error);
    std::filesystem::path part = to;
    part += ".part";
    if (!keep_png(surface, part, error)) {
        std::filesystem::remove(part, fs_error);
        return false;
    }
    put_in_place(part, to, fs_error);
    if (fs_error) {
        error = "it could not be kept: " + fs_error.message();
        std::filesystem::remove(part, fs_error);
        return false;
    }
    return true;
}

}  // namespace launcher
