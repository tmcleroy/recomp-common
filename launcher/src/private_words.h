// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// What a log sent for help must not tell (report.h): people attach it to public pages. Taken out: the internet and home addresses
// in it, this player's and the other's (IPv4, IPv6, a network card's), a match's code, the service's secrets and tokens, and the
// user's name in a folder's path. What helps is kept: which kind each address was, whether two are the same one (they are numbered),
// and the ports: "seen as [internet address 1]:7845". The log on the player's own disk is not changed.

#include <cctype>
#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace launcher {

class PrivateWords {
public:
    // `text` with them taken out. One object for all of a report: the same address has the same number all through.
    std::string hide(const std::string& text) { return addresses(codes(secrets(user_names(text)))); }

private:
    std::map<std::string, std::string> names_;  // an address as it was written (without its port), and what stands for it
    std::map<std::string, int> counts_;         // how many of each kind

    static bool digit(char c) { return c >= '0' && c <= '9'; }
    static bool letter(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }
    static bool hex(char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; }
    static char lower(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    // (`word`, in small letters, at `at`)
    static bool here(const std::string& text, size_t at, const char* word) {
        for (; *word; word++, at++) {
            if (at >= text.size() || lower(text[at]) != *word) {
                return false;
            }
        }
        return true;
    }

    // The folder after Users, home or media in a path (macOS, Linux, Windows); with doubled or escaped slashes too, as JSON writes them
    static std::string user_names(const std::string& text) {
        std::string out;
        for (size_t at = 0; at < text.size();) {
            const auto slash = [&](size_t i) { return i < text.size() && (text[i] == '/' || text[i] == '\\'); };
            size_t length = 0;
            if (slash(at)) {
                size_t from = at;
                while (slash(from)) {
                    from++;
                }
                for (const char* folder : {"users", "home", "media"}) {
                    if (here(text, from, folder) && slash(from + std::strlen(folder))) {
                        length = from + std::strlen(folder) - at;
                        while (slash(at + length)) {
                            length++;
                        }
                        break;
                    }
                }
            }
            if (!length) {
                out += text[at++];
                continue;
            }
            out.append(text, at, length);
            at += length;
            // (a name can have spaces: up to the next slash, or, where the path ends with it, the line's or the quote's end)
            size_t end = at;
            while (end < text.size() && !slash(end) && !std::strchr("\n\r\t\"'<>|:;,)", text[end])) {
                end++;
            }
            if (!slash(end)) {
                end = at;
                while (end < text.size() && !slash(end) && !std::strchr("\n\r\t\"'<>|:;,) ", text[end])) {
                    end++;
                }
            }
            if (end > at) {
                out += "[user]";
            }
            at = end;
        }
        return out;
    }

    // secret=..., "token":"...", password: ...: the value
    static std::string secrets(const std::string& text) {
        std::string out;
        for (size_t at = 0; at < text.size();) {
            size_t length = 0;
            if (at == 0 || !letter(text[at - 1])) {
                for (const char* word : {"secret", "token", "password", "credential", "username", "authorization"}) {
                    if (here(text, at, word)) {
                        length = std::strlen(word);
                        break;
                    }
                }
            }
            if (!length) {
                out += text[at++];
                continue;
            }
            size_t value = at + length;
            while (value < text.size() && (text[value] == '"' || text[value] == '\\' || text[value] == ' ')) {
                value++;
            }
            if (value >= text.size() || (text[value] != '=' && text[value] != ':')) {
                out.append(text, at, length);
                at += length;
                continue;
            }
            value++;
            while (value < text.size() && text[value] == ' ') {
                value++;
            }
            const size_t escapes = value;
            while (value < text.size() && (text[value] == '\\' || text[value] == '"')) {
                value++;
            }
            const bool quoted = value > escapes;
            // (Authorization: Bearer ...: the rest of the line)
            const bool line = lower(text[at]) == 'a';
            size_t end = value;
            while (end < text.size() && text[end] != '\n' && text[end] != '\r' && text[end] != '"' && text[end] != '\\' &&
                   (quoted || line || !std::strchr("&, }\t", text[end]))) {
                end++;
            }
            out.append(text, at, value - at);
            if (end > value) {
                out += "[hidden]";
            }
            at = end;
        }
        return out;
    }

    // A match's code, ABC-DEF (ABCDEF in what is sent): found where a line says that it is one, then taken out wherever it is
    static std::string codes(const std::string& text) {
        const auto part = [&](size_t at, size_t count) {
            for (size_t i = at; i < at + count; i++) {
                if (i >= text.size() || !(digit(text[i]) || (text[i] >= 'A' && text[i] <= 'Z'))) {
                    return false;
                }
            }
            return true;
        };
        const auto edge = [&](size_t at) { return at >= text.size() || !(letter(text[at]) || text[at] == '-' || text[at] == '_'); };
        std::set<std::string> found;
        for (size_t start = 0; start < text.size();) {
            size_t end = text.find('\n', start);
            end = end == std::string::npos ? text.size() : end;
            bool says = false;
            for (size_t i = start; i < end && !says; i++) {
                says = here(text, i, "code") || here(text, i, "match") || here(text, i, "--join") || here(text, i, "--watch") ||
                       here(text, i, "/v1/") || here(text, i, "--net-invite");
            }
            for (size_t i = start; says && i < end; i++) {
                if (i > start && !edge(i - 1)) {
                    continue;
                }
                if (part(i, 3) && i + 3 < end && text[i + 3] == '-' && part(i + 4, 3) && edge(i + 7)) {
                    found.insert(text.substr(i, 3) + text.substr(i + 4, 3));
                } else if (part(i, 6) && edge(i + 6)) {
                    // (six letters together are a code only right after what says so)
                    const std::string before = text.substr(start, i - start);
                    const auto after = [&](const char* word) {
                        const size_t size = std::strlen(word);
                        return before.size() >= size && here(before, before.size() - size, word);
                    };
                    if (after("code\":\"") || after("code ") || after("match ") || after("--join ") || after("--watch ") || after("/host/") ||
                        after("/join/") || after("/watch/") || after("/match/") || after("code=")) {
                        found.insert(text.substr(i, 6));
                    }
                }
            }
            start = end + 1;
        }
        if (found.empty()) {
            return text;
        }
        std::string out;
        for (size_t i = 0; i < text.size();) {
            if (i == 0 || edge(i - 1)) {
                if (part(i, 6) && edge(i + 6) && found.count(text.substr(i, 6))) {
                    out += "[match code]";
                    i += 6;
                    continue;
                }
                if (part(i, 3) && i + 3 < text.size() && text[i + 3] == '-' && part(i + 4, 3) && edge(i + 7) &&
                    found.count(text.substr(i, 3) + text.substr(i + 4, 3))) {
                    out += "[match code]";
                    i += 7;
                    continue;
                }
            }
            out += text[i++];
        }
        return out;
    }

    // The length of an IPv4 address at `at`, 0 if there is none (four numbers to 255: a version's can be larger)
    static size_t four(const std::string& text, size_t at, uint32_t* ip) {
        size_t i = at;
        uint32_t value = 0;
        for (int part = 0; part < 4; part++) {
            if (part && (i >= text.size() || text[i++] != '.')) {
                return 0;
            }
            uint32_t number = 0;
            size_t digits = 0;
            while (i < text.size() && digit(text[i]) && digits < 4) {
                number = number * 10 + static_cast<uint32_t>(text[i++] - '0');
                digits++;
            }
            if (!digits || digits > 3 || number > 255) {
                return 0;
            }
            value = value << 8 | number;
        }
        if (i < text.size() && (digit(text[i]) || (text[i] == '.' && i + 1 < text.size() && digit(text[i + 1])))) {
            return 0;
        }
        *ip = value;
        return i - at;
    }

    // An IPv6 address, the whole of `word`: up to eight groups, one :: at most, an IPv4 address in the place of the last two
    static bool six(const std::string& word) {
        int groups = 0;
        bool gap = false, digits = false;
        for (size_t i = 0; i < word.size();) {
            if (word[i] == ':') {
                if (i + 1 < word.size() && word[i + 1] == ':') {
                    if (gap) {
                        return false;
                    }
                    gap = true;
                    i += 2;
                } else if (i == 0 || i + 1 == word.size()) {
                    return false;
                } else {
                    i++;
                }
                continue;
            }
            uint32_t ip = 0;
            if (const size_t length = four(word, i, &ip); length && i + length == word.size()) {
                groups += 2;
                digits = true;
                break;
            }
            size_t length = 0;
            while (i < word.size() && hex(word[i])) {
                digits = digits || digit(word[i]);
                i++;
                length++;
            }
            if (!length || length > 4 || (i < word.size() && word[i] != ':')) {
                return false;
            }
            groups++;
        }
        // (a digit in it: ::, or a C++ name such as a::b, is not one)
        return digits && (gap ? groups < 8 : groups == 8);
    }

    static bool hardware(const std::string& word) {
        if (word.size() != 17) {
            return false;
        }
        for (size_t i = 0; i < word.size(); i++) {
            if (i % 3 == 2 ? word[i] != ':' : !hex(word[i])) {
                return false;
            }
        }
        return true;
    }

    static const char* kind(uint32_t ip) {
        const uint32_t a = ip >> 24, b = ip >> 16 & 255;
        return a == 127 || ip == 0                                                      ? "this machine's own address"
               : a == 10 || (a == 172 && b >= 16 && b < 32) || (a == 192 && b == 168) ? "home address"
               : a == 169 && b == 254                                                  ? "link-local address"
               : a == 100 && b >= 64 && b < 128                                        ? "provider's or VPN address"
                                                                                       : "internet address";
    }
    static const char* kind(const std::string& word) {
        uint32_t ip = 0;
        const size_t last = word.rfind(':');
        if (word.find('.') != std::string::npos && four(word, last + 1, &ip)) {
            return kind(ip);  // (an IPv4 address as IPv6 writes it)
        }
        return word == "::1"                                                       ? "this machine's own address"
               : here(word, 0, "fe8") || here(word, 0, "fe9") || here(word, 0, "fea") || here(word, 0, "feb") ? "link-local address"
               : (here(word, 0, "fc") || here(word, 0, "fd")) && word.find(':') == 4                             ? "home address"
                                                                                                                  : "internet address";
    }

    std::string name(std::string word, std::string what, const std::string& before) {
        for (char& c : word) {
            c = lower(c);
        }
        if (const auto at = names_.find(word); at != names_.end()) {
            return at->second;
        }
        static const std::string relay = "relay address ";
        if (before.size() >= relay.size() && before.compare(before.size() - relay.size(), relay.size(), relay) == 0) {
            what = "relay's address";
        }
        return names_[word] = "[" + what + " " + std::to_string(++counts_[what]) + "]";
    }

    std::string addresses(const std::string& text) {
        std::string out;
        for (size_t at = 0; at < text.size();) {
            const char c = text[at];
            // (not in the middle of a number or a word: 1.2.3.4.5, std::dead)
            const bool begins = at == 0 || !(letter(text[at - 1]) || text[at - 1] == '_' || text[at - 1] == ':');
            if (begins && (hex(c) || c == ':')) {
                size_t end = at;
                while (end < text.size() && (hex(text[end]) || text[end] == ':' || text[end] == '.')) {
                    end++;
                }
                std::string word = text.substr(at, end - at);
                while (!word.empty() && (word.back() == '.' || (word.back() == ':' && !(word.size() > 1 && word[word.size() - 2] == ':')))) {
                    word.pop_back();  // (the sentence's end)
                }
                const bool ends = at + word.size() >= text.size() || !(letter(text[at + word.size()]) || text[at + word.size()] == '_');
                std::string port;
                const char* what = nullptr;
                if (ends && hardware(word)) {
                    what = "network card's address";
                } else if (ends && six(word)) {
                    what = kind(word);
                } else if (const size_t colon = word.rfind(':'); ends && colon != std::string::npos && word.find(':') != colon && six(word.substr(0, colon))) {
                    port = word.substr(colon);  // (a port after it, with no brackets)
                    word.resize(colon);
                    what = kind(word);
                }
                if (what) {
                    const size_t length = word.size() + port.size();
                    out += name(word, what, out) + port;
                    at += length;
                    if (at < text.size() && text[at] == '%') {  // (fe80::1%en0: which card)
                        at++;
                        while (at < text.size() && letter(text[at])) {
                            at++;
                        }
                    }
                    continue;
                }
            }
            if (digit(c) && (at == 0 || !(digit(text[at - 1]) || (text[at - 1] == '.' && at > 1 && digit(text[at - 2]))))) {
                uint32_t ip = 0;
                if (const size_t length = four(text, at, &ip)) {
                    out += name(text.substr(at, length), kind(ip), out);
                    at += length;
                    continue;
                }
            }
            out += c;
            at++;
        }
        return out;
    }
};

}  // namespace launcher
