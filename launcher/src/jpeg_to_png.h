// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// A JPEG made a PNG: a cover some thumbnail repositories keep as a JPEG (named .png or .jpg), kept as the PNG the
// launcher's tiles and the games' Side art read (SDL reads PNGs alone)
#pragma once

#include <filesystem>
#include <string>

namespace launcher {

// The JPEG `from` written as the PNG `to`; false, with `error` saying why, when it could not be read or written
bool jpeg_to_png(const std::filesystem::path& from, const std::filesystem::path& to, std::string& error);
// A picture of the player's, a PNG or a JPEG whatever it is named, written as the PNG `to`, no longer than 1600 pixels on a
// side (a photo from a phone has 4000, and a tile is a few hundred); `to` is as it was when it could not be
bool picture_to_png(const std::filesystem::path& from, const std::filesystem::path& to, std::string& error);

}  // namespace launcher
