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

    // What a log must not tell (private_words.h), in the games' own words
    write(logs / "game.log",
          "online: the internet sees this machine at 203.0.113.77:7845 now (it was 198.51.100.4:61022)\n"
          "online: intro 1, stun servers 3, seen as '203.0.113.77:7845'\n"
          "online: network check: 2 of 3 STUN servers answered in 3 seconds (seen as 203.0.113.77:7845)\n"
          "online: the router forwards a port: UPnP at 192.""168.1.1, 203.0.113.77:7846 to this machine's UDP port 7845\n"
          "online: no forward from the router: UPnP: the router's own address outside is 100.72.3.4.\n"
          "online: relay address 192.0.2.200:50123\n"
          "relay: to 192.0.2.200:50123 through the relay (52 bytes)\n"
          "online: the match's code is K7M-2QX (seen at 203.0.113.77:7845)\n"
          "online: GET https://example.org/v1/host/K7M2QX?secret=0123abcd: curl 0: {\"code\":\"K7M2QX\",\"token\":\"tok-1\",\"addresses\":"
          "[\"[2001:db8::42]:7845\",\"fe80::1c2:3%en0\",\"10.""0.0.9:7845\"]}\n"
          "online: Joining 2001:db8:1:2:3:4:5:6:7845 (UDP port 7845)\n"
          "to ::ffff:203.0.113.77 and ::1, card a4:83:e7:01:02:03\n"
          "roms /""home/someone/roms/x.zip and C:""\\Users\\Some One\\roms, \"C:""\\\\Users\\\\Some One\\\\x\", \\/""Users\\/someone\\/y\n"
          "SDL 3.4.16, Windows 10.0.26100, driver 10.""0.26100.0, 12:34:56, std::dead::beef, a::b, frame 7845, set GDL-0010, 00:01:02.5\n");
    const std::string sent = support_report("", folder, false);
    for (const char* part : {"203.0.113", "198.51", "192.0.2", "192.""168", "100.72", "10.""0.0.9", "2001", "db8", "fe80", "ffff", "en0", "a4:83", "K7M", "2QX",
                             "0123abcd", "tok-1", "someone", "Some One"}) {
        CHECK(!has(sent, part));
    }
    // (what helps is there: the kind, the same number for the same address, the ports)
    CHECK(has(sent, "at [internet address 1]:7845 now (it was [internet address 2]:61022)"));
    CHECK(has(sent, "seen as '[internet address 1]:7845'"));
    CHECK(has(sent, "UPnP at [home address 1], [internet address 1]:7846 to this machine's UDP port 7845"));
    CHECK(has(sent, "outside is [provider's or VPN address 1].\n"));
    CHECK(has(sent, "relay address [relay's address 1]:50123\n") && has(sent, "to [relay's address 1]:50123 through"));
    CHECK(has(sent, "code is [match code] (seen at"));
    CHECK(has(sent, "/v1/host/[match code]?secret=[hidden] curl 0: {\"code\":\"[match code]\",\"token\":\"[hidden]\""));
    CHECK(has(sent, "[internet address 3]]:7845\",\"[link-local address 1]\",\"[home address 2]:7845\""));
    CHECK(has(sent, "Joining [internet address 4]:7845 (UDP port 7845)"));
    CHECK(has(sent, "/""home/[user]/roms/x.zip") && has(sent, "C:""\\Users\\[user]\\roms") && has(sent, "\\/""Users\\/[user]\\/y"));
    // (and what only looks like an address is left)
    CHECK(has(sent, "SDL 3.4.16, Windows 10.0.26100, driver 10.""0.26100.0, 12:34:56, std::dead::beef, a::b, frame 7845, set GDL-0010, 00:01:02.5"));
    // (one address, one number, through all of a report)
    PrivateWords words;
    CHECK(words.hide("203.0.113.5") == "[internet address 1]" && words.hide("198.51.100.1 203.0.113.5:80") == "[internet address 2] [internet address 1]:80");
    CHECK(words.hide(words.hide("at 203.0.113.5")) == "at [internet address 1]");
    // (a log cut to its end begins with a whole line)
    write(logs / "game.log", "seen at 203.0.113.5\nthe end\n");
    CHECK(file_text(logs / "game.log", 14) == "[... the start left out ...]\nthe end\n");

    fs::remove_all(folder);
    if (failures == 0) {
        std::printf("report_test: all as it should be\n");
    }
    return failures ? 1 : 0;
}
