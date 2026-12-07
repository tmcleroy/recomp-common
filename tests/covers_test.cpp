// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "../launcher/src/covers.cpp"
#include <cassert>
#include <iostream>

int main() {
    // (a cover's address: the file's name as a URL takes it, after the place with or without its last /)
    assert(launcher::url_encoded("Street Fighter Alpha 3: Max/x") == "Street%20Fighter%20Alpha%203%3A%20Max%2Fx");
    assert(launcher::cover_url("https://x/Named_Boxarts/", "Ghouls'n Ghosts (World)") == "https://x/Named_Boxarts/Ghouls%27n%20Ghosts%20%28World%29.png");
    assert(launcher::cover_url("https://x/Named_Boxarts", "1944_ The Loop Master") == "https://x/Named_Boxarts/1944_%20The%20Loop%20Master.png");
    // (a cover named by its whole address, in another repository: its own folder, the file's name encoded, .png or not)
    assert(launcher::cover_url("https://x/A/", "https://y/Atomiswave/master/Named_Boxarts/Dolphin Blue") == "https://y/Atomiswave/master/Named_Boxarts/Dolphin%20Blue.png");
    assert(launcher::cover_url("https://x/A/", "https://y/B/Fist Of The North Star.png") == "https://y/B/Fist%20Of%20The%20North%20Star.png");
    std::cout << "ok: a cover's address\n";
    // (the player's own first, else the one downloaded)
    const std::filesystem::path dir = std::filesystem::temp_directory_path() / "covers_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir / "downloaded");
    assert(launcher::find_cover(dir, "sf2").empty());
    std::ofstream(launcher::downloaded_cover(dir, "sf2")) << "x";
    assert(launcher::find_cover(dir, "sf2") == launcher::downloaded_cover(dir, "sf2"));
    std::ofstream(dir / "sf2.png") << "x";
    assert(launcher::find_cover(dir, "sf2") == dir / "sf2.png");
    std::cout << "ok: the player's own cover before one downloaded\n";
    // (several to choose from: the one chosen where it is there, else the first; the player's own before any)
    std::filesystem::remove(dir / "sf2.png");
    assert(launcher::downloaded_cover(dir, "sf2", 2) == dir / "downloaded" / "sf2-3.png");
    assert(launcher::find_cover(dir, "sf2", 2) == launcher::downloaded_cover(dir, "sf2"));
    std::ofstream(launcher::downloaded_cover(dir, "sf2", 2)) << "x";
    assert(launcher::find_cover(dir, "sf2", 2) == dir / "downloaded" / "sf2-3.png");
    assert(!launcher::own_cover(dir, "sf2"));
    std::ofstream(dir / "sf2.png") << "x";
    assert(launcher::own_cover(dir, "sf2") && launcher::find_cover(dir, "sf2", 2) == dir / "sf2.png");
    const auto names = launcher::cover_names(" Final Fight (World) || Final Fight (Japan)||  ||Final Fight (USA) ");
    assert(names.size() == 3 && names[0] == "Final Fight (World)" && names[1] == "Final Fight (Japan)" && names[2] == "Final Fight (USA)");
    assert(launcher::cover_names("One").size() == 1 && launcher::cover_names("").empty());
    std::cout << "ok: several covers, the one chosen shown\n";
    // (a download: a PNG kept, anything else not, and a missing one said apart; file:// as curl takes it)
    const char png[] = "\x89PNG\r\n\x1a\nrest";
    std::ofstream(dir / "a.png", std::ios::binary).write(png, sizeof png - 1);
    std::ofstream(dir / "b.png") << "<html>not one</html>";
    std::string error;
    const std::string base = "file://" + dir.string() + "/";
    assert(launcher::download_cover(base + "a.png", dir / "got" / "a.png", error) == launcher::Downloaded::Got);
    assert(std::filesystem::file_size(dir / "got" / "a.png") == sizeof png - 1);
    assert(launcher::download_cover(base + "b.png", dir / "got" / "b.png", error) == launcher::Downloaded::NotFound);
    assert(!std::filesystem::exists(dir / "got" / "b.png") && !std::filesystem::exists(dir / "got" / "b.png.part"));
    std::filesystem::remove_all(dir);
    std::cout << "ok: a downloaded cover kept only if it is a PNG\n";
}
