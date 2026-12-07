// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// Covers: a tall picture (2:3) for each game's tile in the Library, with Filter & Sort > Pictures > Cover
// ([games] pictures=cover). Nothing of the kind is shipped: a cover is the player's own PNG, put in the covers folder
// and named after the game's id ("vsav.png"), or one the player asked to be fetched from SteamGridDB
// (steamgriddb.com, where players share game art) with their own key, which is kept in that folder's steamgriddb/.
// Their own comes first. A game with neither shows its other picture, whole.

#include <filesystem>
#include <string>
#include <vector>

namespace launcher {

// The folder covers are kept in, in the player's folder (a collection's: its own)
std::filesystem::path covers_folder(const std::filesystem::path& player_folder);
// A game's cover, by its id: the player's own, else one fetched; empty if it has none
std::filesystem::path find_cover(const std::filesystem::path& covers, const std::string& id);
// Where a cover fetched for a game is kept
std::filesystem::path fetched_cover(const std::filesystem::path& covers, const std::string& id);

// A game found by SteamGridDB's search: its id there and its name
struct GridGame {
    long long id = 0;
    std::string name;
};
// The games in a search's answer ({"success":true,"data":[{"id":1,"name":"..."}]}), in its order
std::vector<GridGame> grid_games(const std::string& json);
// The pictures' addresses in a grids answer ({"data":[{"url":"https://..."}]}), in its order
std::vector<std::string> grid_urls(const std::string& json);
// Of a search's games, the one whose name is most like `name` (letters and digits alone, case ignored: the same first,
// then one that starts with it); the first if none is; -1 if there are none
int best_game(const std::vector<GridGame>& games, const std::string& name);
// A name as a URL's path takes it
std::string url_encoded(const std::string& text);

// What fetching a game's cover came to
enum class Fetched { Got, NotFound, BadKey, Failed };
// Fetches a game's cover from SteamGridDB, with the player's key, as `to` (a PNG, 2:3; blocks: for another thread).
// `name` is what is searched for. `error` says why, when it is not Got.
Fetched fetch_cover(const std::string& key, const std::string& name, const std::filesystem::path& to, std::string& error);

}  // namespace launcher
