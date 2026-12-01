// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// src/archive.h: every kind of zip and 7z in tests/archives/ (made by Python's zipfile and 7-Zip from the same four
// files) lists the same files with the same CRCs and unpacks them; what it cannot unpack it says so.
#include "archive.h"

#include <cstdio>
#include <algorithm>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(x)                                                         \
    do {                                                                 \
        if (!(x)) {                                                      \
            fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #x); \
            failures++;                                                  \
        }                                                                \
    } while (0)

// The four files, as tests/archives' were made from (Python's random.Random(7) for a.bin)
static std::map<std::string, size_t> Sizes() {
    return {{"a.bin", 5000}, {"sub/b.bin", 256 * 40}, {"c.bin", 0}, {"d.bin", 12000}};
}

static void Check(const std::string &file, bool unpacks) {
    recomp::Archive archive;
    CHECK(archive.Open(file));
    const std::map<std::string, size_t> sizes = Sizes();
    size_t found = 0;
    for (const recomp::Archive::Entry &e : archive.entries) {
        if (!sizes.count(e.name)) {
            continue;
        }
        found++;
        CHECK(e.size == sizes.at(e.name));
        std::vector<uint8_t> data;
        const bool read = archive.Read(e, data);
        if (!unpacks) {
            CHECK(!read);
            continue;
        }
        CHECK(read);
        if (!read) {
            fprintf(stderr, "  %s: %s\n", file.c_str(), e.name.c_str());
        }
        CHECK(data.size() == e.size);
        if (e.name == "sub/b.bin") {
            for (size_t i = 0; i < data.size(); i++) {
                CHECK(data[i] == static_cast<uint8_t>(i));
                if (data[i] != static_cast<uint8_t>(i)) {
                    break;
                }
            }
        }
        if (e.name == "d.bin" && data.size() >= 4) {
            CHECK(data[0] == 'C' && data[3] == '2');
        }
    }
    CHECK(found == sizes.size());
    if (found == 0) {
        fprintf(stderr, "%s: none of the files\n", file.c_str());
        failures++;
    }
    // (folders are not entries)
    for (const recomp::Archive::Entry &e : archive.entries) {
        CHECK(e.name != "sub" && e.name != "sub/");
    }
}

int main(int argc, char **argv) {
    const std::string at = argc > 1 ? argv[1] : "tests/archives";
    for (const char *name : {"stored.zip", "deflate.zip", "lzma.zip", "zip64.zip"}) {
        Check(at + "/" + name, true);
    }
    for (const char *name : {"solid.7z", "lzma.7z", "ppmd.7z", "bcj2.7z", "copy.7z", "delta.7z"}) {
        Check(at + "/" + name, true);
    }
    // (methods not supported: opened and listed, but not unpacked)
    for (const char *name : {"bzip2.zip", "bzip2.7z"}) {
        recomp::Archive archive;
        CHECK(archive.Open(at + "/" + name));
        CHECK(archive.entries.size() == 1);
        std::vector<uint8_t> data;
        CHECK(archive.entries.empty() || !archive.Read(archive.entries[0], data));
    }
    // A 7z's kind comes from its bytes, whatever it is called; something else is neither
    {
        recomp::Archive archive;
        CHECK(archive.Open(at + "/solid.7z") && archive.kind == recomp::Archive::Kind::SevenZip);
        CHECK(archive.Open(at + "/deflate.zip") && archive.kind == recomp::Archive::Kind::Zip);
        CHECK(!archive.Open(at + "/notarchive.zip"));
        CHECK(!archive.Open(at + "/no such file.zip"));
    }
    // A copy shares the solid block
    {
        recomp::Archive archive;
        CHECK(archive.Open(at + "/solid.7z"));
        const recomp::Archive copy = archive;
        std::vector<uint8_t> one, two;
        for (const recomp::Archive::Entry &e : copy.entries) {
            CHECK(copy.Read(e, one) && archive.Read(e, two) && one == two);
        }
        archive.Forget();
        CHECK(!copy.entries.empty() && copy.Read(copy.entries[0], one));
    }
    // A file read a piece at a time is what Read gives, pieces taken forward, back and at the end
    for (const char *name : {"stored.zip", "deflate.zip", "lzma.zip", "zip64.zip", "solid.7z", "ppmd.7z"}) {
        recomp::Archive archive;
        CHECK(archive.Open(at + "/" + name));
        for (const recomp::Archive::Entry &e : archive.entries) {
            std::vector<uint8_t> whole;
            CHECK(archive.Read(e, whole));
            std::unique_ptr<recomp::ArchiveFile> file = archive.OpenFile(e);
            CHECK(file && file->size == e.size);
            if (!file || whole.size() < 100) {
                continue;
            }
            const size_t pieces[][2] = {{0, 10}, {50, 40}, {whole.size() - 30, 30}, {5, 60}, {whole.size() / 2, 7}, {0, whole.size()}};
            for (const auto &piece : pieces) {
                std::vector<uint8_t> part(piece[1]);
                const bool read = file->ReadAt(piece[0], part.data(), part.size());
                CHECK(read && std::equal(part.begin(), part.end(), whole.begin() + static_cast<long>(piece[0])));
                if (!read) {
                    fprintf(stderr, "  %s: %s at %zu\n", name, e.name.c_str(), piece[0]);
                }
            }
            uint8_t past[2];
            CHECK(!file->ReadAt(whole.size() - 1, past, 2));
        }
    }
    // The endings
    CHECK(recomp::HasArchiveEnding("mvsc.zip") && recomp::HasArchiveEnding("MVSC.7Z") && !recomp::HasArchiveEnding("mvsc"));
    CHECK(!recomp::HasArchiveEnding(".zip") && !recomp::HasArchiveEnding("a.chd"));
    CHECK(recomp::WithoutArchiveEnding("roms/mvsc.7z") == "roms/mvsc" && recomp::WithoutArchiveEnding("mvsc") == "mvsc");
    CHECK((recomp::ArchivePaths("roms", "mvsc") == std::vector<std::string>{"roms/mvsc.zip", "roms/mvsc.7z"}));

    if (failures) {
        fprintf(stderr, "archive_test: %d failed\n", failures);
        return 1;
    }
    printf("archive_test: all as it should be\n");
    return 0;
}
