// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "../launcher/src/covers.cpp"
#include <cassert>
#include <iostream>

int main() {
    // (SteamGridDB's search answer: ids and names, an escaped one read back)
    const auto games = launcher::grid_games(
        R"({"success":true,"data":[{"types":["steam"],"id":5248,"name":"Street Fighter Alpha 3 MAX","verified":true},)"
        R"({"types":[],"id":17,"name":"Street Fighter Alpha 3","release_date":915148800,"verified":true},)"
        R"({"id":9,"name":"Vampire Savior: The Lord of Vampire é \"x\""}]})");
    assert(games.size() == 3 && games[0].id == 5248 && games[1].id == 17 && games[1].name == "Street Fighter Alpha 3");
    assert(games[2].name == "Vampire Savior: The Lord of Vampire \xc3\xa9 \"x\"");
    assert(launcher::best_game(games, "Street Fighter Alpha 3") == 1);
    assert(launcher::best_game(games, "street fighter alpha-3 max") == 0);
    assert(launcher::best_game(games, "Vampire Savior") == 2);
    assert(launcher::best_game(games, "Something else") == 0);
    assert(launcher::best_game({}, "x") == -1);
    std::cout << "ok: a search's games, the one named alike chosen\n";
    // (a grids answer: the pictures' addresses, https only, an author's object skipped)
    const auto urls = launcher::grid_urls(
        R"({"success":true,"data":[{"id":1,"score":0,"style":"alternate","width":600,"height":900,"nsfw":false,)"
        R"("url":"https:\/\/cdn2.steamgriddb.com\/grid\/a.png","thumb":"https://x/t.png","author":{"name":"me","url":"https://y"}},)"
        R"({"id":2,"url":"http://insecure/b.png"},{"id":3,"url":"https://cdn2.steamgriddb.com/grid/c.png"}]})");
    assert(urls.size() == 2 && urls[0] == "https://cdn2.steamgriddb.com/grid/a.png" && urls[1] == "https://cdn2.steamgriddb.com/grid/c.png");
    assert(launcher::grid_urls(R"({"success":true,"data":[]})").empty());
    assert(launcher::grid_urls(R"({"success":false,"errors":["Game not found"]})").empty());
    std::cout << "ok: a grids answer's addresses, the author's skipped\n";
    assert(launcher::url_encoded("Street Fighter Alpha 3: Max/x") == "Street%20Fighter%20Alpha%203%3A%20Max%2Fx");
    // (the player's own first, else the one fetched)
    const std::filesystem::path dir = std::filesystem::temp_directory_path() / "covers_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir / "steamgriddb");
    assert(launcher::find_cover(dir, "sf2").empty());
    std::ofstream(launcher::fetched_cover(dir, "sf2")) << "x";
    assert(launcher::find_cover(dir, "sf2") == launcher::fetched_cover(dir, "sf2"));
    std::ofstream(dir / "sf2.png") << "x";
    assert(launcher::find_cover(dir, "sf2") == dir / "sf2.png");
    std::filesystem::remove_all(dir);
    std::cout << "ok: the player's own cover before one fetched\n";
}
