// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// The saved scenes' list, and the viewer's page with one in it (src/scene_page.h).
#include "scene_page.h"

#include <cstdio>

namespace fs = std::filesystem;
using namespace recomp::scenes;

static int failures = 0;
#define CHECK(x)                                                         \
    do {                                                                 \
        if (!(x)) {                                                      \
            std::fprintf(stderr, "%s:%d: FAILED: %s\n", __FILE__, __LINE__, #x); \
            failures++;                                                  \
        }                                                                \
    } while (0)

static void write(const fs::path &path, const std::string &text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

int main() {
    const fs::path root = fs::temp_directory_path() / "recomp-scene-page-test";
    fs::remove_all(root);
    const fs::path exports = root / "exports";
    CHECK(List(exports).empty()); // (no folder at all)
    write(exports / "scenes" / "a still" / "scene.json", "{\n  \"kind\": \"scene\",\n  \"frame\": 7\n}\n");
    write(exports / "scenes" / "a still" / "picture.png", "P");
    write(exports / "scenes" / "a \"clip\" & more" / "scene.json", "{\n  \"kind\": \"clip\",\n  \"fps\": 60,\n  \"frames\": 90,\n}\n");
    write(exports / "scenes" / "a \"clip\" & more" / "picture" / "0001.png", "P");
    write(exports / "scenes" / "a \"clip\" & more" / "objects" / "0001.png", "ab");
    write(exports / "scenes" / "a \"clip\" & more" / "entries" / "0001.json", "{}");
    write(exports / "scenes" / "a \"clip\" & more" / "entry-map" / "0001.png", "M");
    write(exports / "scenes" / "cut off" / "objects" / "0001.png", "ab");                         // (no scene.json)
    write(exports / "scenes" / "empty" / "scene.json", "{ \"kind\": \"clip\", \"frames\": 0 }");
    write(exports / "stages" / "a stage" / "stage.json", "{ \"kind\": \"stage\", \"stage\": \"Ryu \\\"B\\\"\", \"frames\": 3 }");
    write(exports / "stages" / "a stage" / "stage.png", "S");
    const auto now = fs::file_time_type::clock::now();
    fs::last_write_time(exports / "stages" / "a stage" / "stage.json", now - std::chrono::hours(2));
    fs::last_write_time(exports / "scenes" / "a still" / "scene.json", now - std::chrono::hours(1));
    const std::vector<Saved> list = List(exports);
    CHECK(list.size() == 3);
    if (list.size() == 3) {
        CHECK(list[0].kind == Saved::Clip && list[0].seconds == 1.5 && list[0].picture.filename() == "0001.png");
        CHECK(list[1].kind == Saved::Scene && list[1].picture.filename() == "picture.png");
        CHECK(list[2].kind == Saved::Stage && list[2].stage == "Ryu \"B\"" && list[2].picture.filename() == "stage.png");
        CHECK(list[1].when - list[2].when >= 3598 && list[1].when - list[2].when <= 3602);
    }

    // The viewer with the clip in it: what it shows and nothing else, before the last </body>
    write(root / "viewer.html", "<html><body>'</body>' <p></body></html>");
    const fs::path page = exports / kPageFile;
    std::string why, html;
    CHECK(WritePage(root / "viewer.html", exports / "scenes" / "a \"clip\" & more", page, why) && why.empty());
    CHECK(detail::ReadFile(page, html));
    CHECK(html.rfind("<html><body>'</body>' <p><script type=\"application/x-scene-file\"", 0) == 0);
    CHECK(html.find("data-path=\"a &quot;clip&quot; &amp; more/objects/0001.png\">YWI=</script>") != std::string::npos);
    CHECK(html.find("more/scene.json\"") != std::string::npos);
    CHECK(html.find("/picture/") == std::string::npos && html.find("entries/") == std::string::npos && html.find("entry-map/") == std::string::npos);
    CHECK(html.size() > 14 && html.substr(html.size() - 14) == "</body></html>");
    // (written over by the next; left as it is when the next can't be made)
    CHECK(WritePage(root / "viewer.html", exports / "scenes" / "a still", page, why));
    CHECK(!WritePage(root / "viewer.html", exports / "scenes" / "gone", page, why) && !why.empty());
    CHECK(!WritePage(root / "no viewer.html", exports / "scenes" / "a still", page, why));
    CHECK(detail::ReadFile(page, html) && html.find("a still/scene.json") != std::string::npos);
    CHECK(!fs::exists(exports / "scene-viewer.html.part"));

    CHECK(detail::Base64("") == "" && detail::Base64("a") == "YQ==" && detail::Base64("abc") == "YWJj" && detail::Base64("\xff\xfe\xfd") == "//79");

    write(root / "App" / "Resources" / "viewer.html", "x");
    fs::create_directories(root / "App" / "MacOS");
    CHECK(!Shipped(root / "App" / "MacOS", "viewer.html").empty());
    CHECK(Shipped(root / "App" / "MacOS", "other.html").empty());
    fs::remove_all(root);
    if (failures) {
        return 1;
    }
    std::puts("scene_page_test: all as it should be");
    return 0;
}
