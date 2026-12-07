// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "covers.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>

#include "run_program.h"

namespace launcher {

std::filesystem::path covers_folder(const std::filesystem::path& player_folder) {
    return player_folder / "covers";
}

std::filesystem::path fetched_cover(const std::filesystem::path& covers, const std::string& id) {
    return covers / "steamgriddb" / (id + ".png");
}

std::filesystem::path find_cover(const std::filesystem::path& covers, const std::string& id) {
    std::error_code error;
    for (const std::filesystem::path& one : {covers / (id + ".png"), fetched_cover(covers, id)}) {
        if (std::filesystem::is_regular_file(one, error)) {
            return one;
        }
    }
    return {};
}

// A string's value in JSON from `at` (its opening quote), with its escapes read (\uXXXX as UTF-8); `at` left after it
static std::string json_string(const std::string& json, size_t& at) {
    std::string value;
    for (at++; at < json.size() && json[at] != '"'; at++) {
        if (json[at] != '\\' || at + 1 >= json.size()) {
            value += json[at];
            continue;
        }
        const char c = json[++at];
        if (c == 'u' && at + 4 < json.size()) {
            const unsigned code = static_cast<unsigned>(std::strtoul(json.substr(at + 1, 4).c_str(), nullptr, 16));
            at += 4;
            if (code < 0x80) {
                value += static_cast<char>(code);
            } else if (code < 0x800) {
                value += static_cast<char>(0xC0 | (code >> 6));
                value += static_cast<char>(0x80 | (code & 0x3F));
            } else {
                value += static_cast<char>(0xE0 | (code >> 12));
                value += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                value += static_cast<char>(0x80 | (code & 0x3F));
            }
        } else {
            value += c == 'n' ? '\n' : c == 't' ? '\t' : c;
        }
    }
    at++;
    return value;
}

// Each object of the answer's "data" list, as its key's values: the strings and numbers at its top level
template <typename Each>
static void each_entry(const std::string& json, Each each) {
    size_t at = json.find("\"data\"");
    if (at == std::string::npos || (at = json.find('[', at)) == std::string::npos) {
        return;
    }
    int depth = 0;
    std::string key, last;
    bool want_value = false;
    std::vector<std::pair<std::string, std::string>> fields;
    for (at++; at < json.size();) {
        const char c = json[at];
        if (c == '"') {
            std::string text = json_string(json, at);
            if (depth == 1 && want_value) {
                fields.emplace_back(key, text);
                want_value = false;
            } else if (depth == 1) {
                key = text;
            }
            continue;
        }
        if (c == ':' && depth == 1) {
            want_value = true;
        } else if (c == ',' && depth == 1) {
            want_value = false;
        } else if (c == '{' || c == '[') {
            want_value = false;  // (an object or list as a value: not one of ours; or a new entry)
            depth++;
        } else if (c == '}' || c == ']') {
            if (depth == 0) {
                return;  // (the list's end)
            }
            want_value = false;  // (true, false or null: the last value)
            if (--depth == 0) {
                each(fields);
                fields.clear();
            }
        } else if (depth == 1 && want_value && (std::isdigit(static_cast<unsigned char>(c)) || c == '-')) {
            size_t end = at;
            while (end < json.size() && (std::isalnum(static_cast<unsigned char>(json[end])) || json[end] == '-' || json[end] == '.')) {
                end++;
            }
            fields.emplace_back(key, json.substr(at, end - at));
            want_value = false;
            at = end;
            continue;
        }
        at++;
    }
}

std::vector<GridGame> grid_games(const std::string& json) {
    std::vector<GridGame> games;
    each_entry(json, [&](const std::vector<std::pair<std::string, std::string>>& fields) {
        GridGame one;
        for (const auto& field : fields) {
            if (field.first == "id") {
                one.id = std::atoll(field.second.c_str());
            } else if (field.first == "name") {
                one.name = field.second;
            }
        }
        if (one.id > 0) {
            games.push_back(one);
        }
    });
    return games;
}

std::vector<std::string> grid_urls(const std::string& json) {
    std::vector<std::string> urls;
    each_entry(json, [&](const std::vector<std::pair<std::string, std::string>>& fields) {
        for (const auto& field : fields) {
            if (field.first == "url" && field.second.rfind("https://", 0) == 0) {
                urls.push_back(field.second);
            }
        }
    });
    return urls;
}

// A name's letters and digits alone, in lower case ("Street Fighter Alpha 3" and "street fighter alpha-3" alike)
static std::string plain(const std::string& text) {
    std::string out;
    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            out += static_cast<char>(std::tolower(c));
        }
    }
    return out;
}

int best_game(const std::vector<GridGame>& games, const std::string& name) {
    if (games.empty()) {
        return -1;
    }
    const std::string want = plain(name);
    for (size_t i = 0; i < games.size(); i++) {
        if (plain(games[i].name) == want) {
            return static_cast<int>(i);
        }
    }
    for (size_t i = 0; i < games.size(); i++) {
        if (!want.empty() && plain(games[i].name).rfind(want, 0) == 0) {
            return static_cast<int>(i);
        }
    }
    return 0;
}

std::string url_encoded(const std::string& text) {
    static const char* const kHex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else {
            out += '%';
            out += kHex[c >> 4];
            out += kHex[c & 15];
        }
    }
    return out;
}

// A GET of SteamGridDB's API with the key: its HTTP status (0: no answer) and its body
static int api_get(const std::string& key, const std::string& path, std::string& body) {
    body.clear();
    const int code = run_program(curl_program(),
                                 {"-sS", "--max-time", "15", "-H", "Authorization: Bearer " + key, "-w", "\\n%{http_code}",
                                  "https://www.steamgriddb.com/api/v2/" + path},
                                 &body);
    const size_t line = body.rfind('\n');
    if (code != 0 || line == std::string::npos) {
        return 0;
    }
    const int status = std::atoi(body.c_str() + line + 1);
    body.resize(line);
    return status;
}

Fetched fetch_cover(const std::string& key, const std::string& name, const std::filesystem::path& to, std::string& error) {
    std::string body;
    const int found = api_get(key, "search/autocomplete/" + url_encoded(name), body);
    if (found == 401 || found == 403) {
        error = "SteamGridDB did not take the key";
        return Fetched::BadKey;
    }
    if (found != 200) {
        error = found == 0 ? "SteamGridDB could not be reached" : "SteamGridDB answered " + std::to_string(found);
        return Fetched::Failed;
    }
    const std::vector<GridGame> games = grid_games(body);
    const int which = best_game(games, name);
    if (which < 0) {
        error = "not on SteamGridDB";
        return Fetched::NotFound;
    }
    // (a tall cover, 600 x 900 or its double, a still PNG, nothing marked adult or as a joke)
    const int grids = api_get(key,
                              "grids/game/" + std::to_string(games[static_cast<size_t>(which)].id) +
                                  "?dimensions=600x900,342x482,660x930&types=static&mimes=image/png&nsfw=false&humor=false",
                              body);
    if (grids != 200) {
        error = grids == 0 ? "SteamGridDB could not be reached" : "SteamGridDB answered " + std::to_string(grids);
        return grids == 404 ? Fetched::NotFound : Fetched::Failed;
    }
    const std::vector<std::string> urls = grid_urls(body);
    if (urls.empty()) {
        error = "no cover on SteamGridDB";
        return Fetched::NotFound;
    }
    std::error_code fs_error;
    std::filesystem::create_directories(to.parent_path(), fs_error);
    std::filesystem::path part = to;
    part += ".part";
    std::string ignored;
    const int got = run_program(curl_program(), {"-sS", "-f", "-L", "--max-time", "60", "-o", part.u8string(), urls[0]}, &ignored);
    // (a PNG, or nothing: what the tile loads must be one)
    char magic[8] = {};
    std::ifstream(part, std::ios::binary).read(magic, sizeof magic);
    if (got != 0 || std::memcmp(magic, "\x89PNG\r\n\x1a\n", 8) != 0) {
        std::filesystem::remove(part, fs_error);
        error = "the cover could not be downloaded";
        return Fetched::Failed;
    }
    std::filesystem::rename(part, to, fs_error);
    if (fs_error) {
        error = "the cover could not be kept: " + fs_error.message();
        return Fetched::Failed;
    }
    return Fetched::Got;
}

}  // namespace launcher
