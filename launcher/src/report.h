// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// A log to send for help: the game's logs (logs/game.log, written at each start) and the two runs before it
// (game.1.log, game.2.log: rotate_logs), made into one text with the version and the system (support_report) for
// the clipboard (the end of each log) or a file (all of each). The player's home folder is written as ~ in it, and the
// addresses, match codes and secrets are taken out (private_words.h), as it is attached to public pages.

#include "private_words.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace launcher {

// Before a start: game.log becomes game.1.log, game.1.log game.2.log (the oldest goes), so that starting the game again
// to show what went wrong keeps the run that it went wrong in
inline void rotate_logs(const std::filesystem::path& logs) {
    namespace fs = std::filesystem;
    std::error_code error;
    fs::remove(logs / "game.2.log", error);
    if (fs::exists(logs / "game.1.log", error)) {
        fs::rename(logs / "game.1.log", logs / "game.2.log", error);
    }
    if (fs::exists(logs / "game.log", error)) {
        fs::rename(logs / "game.log", logs / "game.1.log", error);
    }
}

// The runs' logs there are, the newest first
inline std::vector<std::filesystem::path> kept_runs(const std::filesystem::path& logs) {
    std::vector<std::filesystem::path> runs;
    for (const char* name : {"game.log", "game.1.log", "game.2.log"}) {
        std::error_code error;
        if (std::filesystem::is_regular_file(logs / name, error)) {
            runs.push_back(logs / name);
        }
    }
    return runs;
}

// A file's text, or "" (at most `cap` bytes: its end, past a cut)
inline std::string file_text(const std::filesystem::path& file, size_t cap = 4u << 20) {
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        return "";
    }
    std::ostringstream all;
    all << in.rdbuf();
    std::string text = all.str();
    if (text.size() > cap) {
        // (from the start of a line: half an address would not be known for one)
        const size_t line = text.find('\n', text.size() - cap);
        text = "[... the start left out ...]\n" + (line == std::string::npos ? "" : text.substr(line + 1));
    }
    return text;
}

// The last `count` lines of a text
inline std::string last_lines(const std::string& text, size_t count) {
    size_t at = text.size();
    if (at && text[at - 1] == '\n') {
        at--;
    }
    size_t seen = 0;
    while (at > 0) {
        if (text[at - 1] == '\n' && ++seen == count) {
            return "[... earlier lines left out ...]\n" + text.substr(at);
        }
        at--;
    }
    return text;
}

// `home` written as ~ (both ways of writing its slashes, on Windows)
inline std::string without_home(std::string text, std::string home) {
    while (home.size() > 1 && (home.back() == '/' || home.back() == '\\')) {
        home.pop_back();
    }
    if (home.size() < 2) {
        return text;
    }
    std::vector<std::string> forms = {home};
    std::string other = home;
    std::replace(other.begin(), other.end(), '\\', '/');
    if (other != home) {
        forms.push_back(other);
    }
    for (const std::string& form : forms) {
        for (size_t at = text.find(form); at != std::string::npos; at = text.find(form, at + 1)) {
            text.replace(at, form.size(), "~");
        }
    }
    return text;
}

// The player's home folder
inline std::string home_folder() {
#ifdef _WIN32
    const char* home = std::getenv("USERPROFILE");
#else
    const char* home = std::getenv("HOME");
#endif
    return home ? home : "";
}

// A log's time, as the system's clock shows it ("" if there is none)
inline std::string written_text(const std::filesystem::path& file) {
    std::error_code error;
    const auto when = std::filesystem::last_write_time(file, error);
    if (error) {
        return "";
    }
    const auto system = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        when - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
    const std::time_t time = std::chrono::system_clock::to_time_t(system);
    std::tm parts{};
#ifdef _WIN32
    localtime_s(&parts, &time);
#else
    localtime_r(&time, &parts);
#endif
    char text[32];
    std::strftime(text, sizeof text, "%Y-%m-%d %H:%M", &parts);
    return text;
}

// The text to send: `about` (the version, the system...), the game's settings.ini, then the runs' logs in `folder`
// (whole: `whole`; or each one's last `lines`). `words`: a report of several games' own, so that an address has one number in it.
inline std::string support_report(const std::string& about, const std::filesystem::path& folder, bool whole, size_t lines = 150,
                                  PrivateWords* words = nullptr) {
    std::string text = about;
    if (!text.empty() && text.back() != '\n') {
        text += '\n';
    }
    const std::vector<std::filesystem::path> runs = kept_runs(folder / "logs");
    if (runs.empty()) {
        text += "\n(no log yet: this game hasn't been played)\n";
    }
    for (size_t i = 0; i < runs.size(); i++) {
        static const char* const names[] = {"the last run", "the run before", "two runs ago"};
        text += "\n--- " + runs[i].filename().string() + " (" + names[std::min<size_t>(i, 2)] + ", " + written_text(runs[i]) + ") ---\n";
        std::string log = file_text(runs[i]);
        text += whole ? log : last_lines(log, lines);
        if (!text.empty() && text.back() != '\n') {
            text += '\n';
        }
    }
    if (std::string settings = file_text(folder / "settings.ini", 64u << 10); !settings.empty()) {
        text += "\n--- settings.ini ---\n" + settings;
        if (text.back() != '\n') {
            text += '\n';
        }
    }
    PrivateWords own;
    return (words ? *words : own).hide(without_home(text, home_folder()));
}

// macOS's own notes of a program that crashed (DiagnosticReports/<program>-<when>.ips): the newest two of `programs` from the
// last two weeks, without the lines that name this Mac. "" when there are none.
inline std::string crash_notes(const std::filesystem::path& folder, const std::vector<std::string>& programs) {
    namespace fs = std::filesystem;
    std::vector<std::pair<fs::file_time_type, fs::path>> notes;
    std::error_code error;
    for (fs::directory_iterator at(folder, error), end; !error && at != end; at.increment(error)) {
        const std::string name = at->path().filename().string();
        if (at->path().extension() != ".ips") {
            continue;
        }
        for (const std::string& program : programs) {
            std::error_code gone;
            const auto when = fs::last_write_time(at->path(), gone);
            // (<program>-2026-..: not tekken2's for tekken)
            if (!gone && name.rfind(program + "-20", 0) == 0 && fs::file_time_type::clock::now() - when < std::chrono::hours(24 * 14)) {
                notes.push_back({when, at->path()});
                break;
            }
        }
    }
    std::sort(notes.begin(), notes.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::string text;
    for (size_t i = 0; i < notes.size() && i < 2; i++) {
        text += "\n--- " + notes[i].second.filename().string() + " ---\n";
        std::istringstream lines(file_text(notes[i].second, 256u << 10));
        for (std::string line; std::getline(lines, line);) {
            if (line.find("crashReporterKey") == std::string::npos && line.find("sleepWakeUUID") == std::string::npos &&
                line.find("bootSessionUUID") == std::string::npos) {
                text += line + "\n";
            }
        }
    }
    return text;
}

}  // namespace launcher
