// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// Covers: a tall picture (2:3) for each game's tile in the Library, with Filter & Sort > Pictures > Cover
// ([games] pictures=cover). None is shipped: a cover is the player's own PNG, put in the covers folder and named after
// the game's id ("vsav.png"), or one the launcher downloads for the player from where the port says
// (Collection::covers_url, a game's CollectionGame::cover_name: a collection of the games' flyers, say), kept in that
// folder's downloaded/. Their own comes first. A game with neither shows its other picture, whole.

#include <filesystem>
#include <string>

namespace launcher {

// The folder covers are kept in, in the player's folder (a collection's: its own)
std::filesystem::path covers_folder(const std::filesystem::path& player_folder);
// A game's cover, by its id: the player's own, else one downloaded; empty if it has none
std::filesystem::path find_cover(const std::filesystem::path& covers, const std::string& id);
// Where a cover downloaded for a game is kept
std::filesystem::path downloaded_cover(const std::filesystem::path& covers, const std::string& id);
// A cover's address: the place's, and the game's file name there with ".png", as a URL takes it ("Final%20Fight%20(World).png")
std::string cover_url(const std::string& place, const std::string& name);
// A name as a URL's path takes it
std::string url_encoded(const std::string& text);

// What downloading a game's cover came to
enum class Downloaded { Got, NotFound, Failed };
// Downloads a cover (a PNG) from `url` as `to` (blocks: for another thread). `error` says why, when it is not Got.
Downloaded download_cover(const std::string& url, const std::filesystem::path& to, std::string& error);

}  // namespace launcher
