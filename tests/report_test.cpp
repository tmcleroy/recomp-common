// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// A log to send for help (launcher/src/report.h): the runs kept, the end of each, and the home folder written as ~.
#include "report.h"

#include <cstdio>
#include <fstream>

static int failures = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::fprintf(stderr, "report_test: %s:%d: %s\n", __FILE__, __LINE__, #x);                                \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static void write(const std::filesystem::path& file, const std::string& text) {
    std::ofstream(file, std::ios::binary) << text;
}

static bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int main() {
    namespace fs = std::filesystem;
    using namespace launcher;
    const fs::path folder = fs::temp_directory_path() / ("report_test_" + std::to_string(std::rand()));
    const fs::path logs = folder / "logs";
    fs::create_directories(logs);

    // (no log yet)
    CHECK(kept_runs(logs).empty());
    CHECK(has(support_report("Port 1.0\n", folder, false), "no log yet"));

    // (three starts and a fourth: the oldest goes, the newest first)
    for (const char* run : {"one", "two", "three", "four"}) {
        rotate_logs(logs);
        write(logs / "game.log", std::string("run ") + run + "\n");
    }
    CHECK(kept_runs(logs).size() == 3);
    CHECK(file_text(logs / "game.log") == "run four\n");
    CHECK(file_text(logs / "game.1.log") == "run three\n");
    CHECK(file_text(logs / "game.2.log") == "run two\n");
    const std::string report = support_report("Port 1.0\nmacOS\n", folder, false);
    CHECK(report.rfind("Port 1.0\nmacOS\n", 0) == 0);
    CHECK(has(report, "run four") && has(report, "run three") && has(report, "run two") && !has(report, "run one"));
    CHECK(report.find("run four") < report.find("run three"));

    // (the end of a long log: its last lines, and a note of what was left out)
    std::string many;
    for (int i = 1; i <= 500; i++) {
        many += "line " + std::to_string(i) + "\n";
    }
    CHECK(last_lines("a\nb\n", 5) == "a\nb\n");
    const std::string tail = last_lines(many, 3);
    CHECK(has(tail, "left out") && has(tail, "line 498\nline 499\nline 500\n") && !has(tail, "line 497\n"));
    write(logs / "game.log", many);
    CHECK(!has(support_report("", folder, false), "line 1\n"));
    CHECK(has(support_report("", folder, true), "line 1\n"));

    // (the home folder: ~, both ways of writing a Windows one; another path left as it is)
    CHECK(without_home("/srv/p1/.config/x and /srv/p1", "/srv/p1/") == "~/.config/x and ~");
    CHECK(without_home("D:\\Profiles\\P1\\AppData and D:/Profiles/P1/x", "D:\\Profiles\\P1") == "~\\AppData and ~/x");
    CHECK(without_home("/opt/game", "/") == "/opt/game");

    // (settings.ini goes with it)
    write(folder / "settings.ini", "[video]\nrenderer=metal\n");
    CHECK(has(support_report("", folder, false), "renderer=metal"));

    // (macOS's notes of a crash: the program's own, without the lines that name the Mac; not another's whose name starts alike)
    write(folder / "tekken-2026-01-02-030405.ips", "{\"app_name\":\"tekken\"}\n\"crashReporterKey\" : \"ABC\"\nthread 0\n");
    write(folder / "tekken2-2026-01-02-030405.ips", "another\n");
    const std::string crash = crash_notes(folder, {"tekken"});
    CHECK(has(crash, "thread 0") && !has(crash, "ABC") && !has(crash, "another"));
    CHECK(crash_notes(folder / "none", {"tekken"}).empty());

    fs::remove_all(folder);
    if (failures == 0) {
        std::printf("report_test: all as it should be\n");
    }
    return failures ? 1 : 0;
}
