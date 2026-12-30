#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#
# tools/flags.sh FLAG_ICONS_DIR
# Makes the launcher's country flags from flag-icons (https://github.com/lipis/flag-icons, MIT; FLAG_ICONS_DIR is its
# npm package unpacked, `npm pack flag-icons`): launcher/flags.png, every ISO country's 4x3 flag at 160x120 in rows of
# 16, by code, and launcher/src/countries.h, the codes and names in that order. Needs Chrome (or CHROME=, a browser with its
# options), ImageMagick (magick) and python3.
set -eu
src=$1
root="$(cd "$(dirname "$0")/.." && pwd)"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 -I - "$src/country.json" "$tmp/list" <<'PY'
import json, sys
names = {"cz": "Czech Republic"}  # (as the translations have it)
countries = sorted((c["code"], names.get(c["code"], c["name"])) for c in json.load(open(sys.argv[1], encoding="utf-8")) if c.get("iso"))
with open(sys.argv[2], "w", encoding="utf-8") as out:
    for code, name in countries:
        out.write(f"{code}\t{name}\n")
PY
# (a browser draws them, all on one page: ImageMagick's own SVG reader left out the white stripes of the USA's, turned South
# Korea's circle on its side and lost Israel's star, among others)
python3 -I - "$tmp/list" "$src/flags/4x3" "$tmp/page.html" <<'PY'
import pathlib, sys
codes = [line.split("\t")[0] for line in open(sys.argv[1], encoding="utf-8")]
page = "<style>body{margin:0;background:#fff;width:2560px;font-size:0}img{width:160px;height:120px}</style>"
page += "".join(f'<img src="{(pathlib.Path(sys.argv[2]).resolve() / (code + ".svg")).as_uri()}">' for code in codes)
open(sys.argv[3], "w", encoding="utf-8").write(page)
PY
rows=$((($(wc -l < "$tmp/list") + 15) / 16))
"${CHROME:-/Applications/Google Chrome.app/Contents/MacOS/Google Chrome}" --headless --disable-gpu --hide-scrollbars --force-device-scale-factor=1 \
    --user-data-dir="$tmp/chrome" --window-size=2560,$((rows * 120)) --screenshot="$tmp/atlas.png" "file://$tmp/page.html" 2> /dev/null
magick "$tmp/atlas.png" -strip -depth 8 -dither None -colors 256 -define png:compression-level=9 PNG8:"$root/launcher/flags.png"
python3 -I - "$tmp/list" "$root/launcher/src/countries.h" <<'PY'
import sys
rows = [line.rstrip("\n").split("\t") for line in open(sys.argv[1], encoding="utf-8")]
with open(sys.argv[2], "w", encoding="utf-8") as out:
    out.write("// SPDX-License-Identifier: GPL-3.0-only\n"
              "// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common\n"
              "// Made by tools/flags.sh from flag-icons (MIT): the countries whose flags are in launcher/flags.png, in its order\n"
              "// (160x120 each, 16 to a row). Don't change it here.\n"
              "#pragma once\n\nnamespace launcher {\n\nstruct CountryFlag {\n    const char* code; // (ISO 3166-1, upper case)\n"
              "    const char* name;\n};\n\n")
    out.write(f"constexpr int kFlagWidth = 160, kFlagHeight = 120, kFlagsAcross = 16, kFlagCount = {len(rows)};\n\n")
    out.write("constexpr CountryFlag kCountryFlags[kFlagCount] = {\n")
    for code, name in rows:
        name = name.replace("\\", "\\\\").replace('"', '\\"')
        out.write(f'    {{"{code.upper()}", "{name}"}},\n')
    out.write("};\n\n} // namespace launcher\n")
PY
echo "flags: $(wc -l < "$tmp/list" | tr -d ' ') countries, launcher/flags.png $(wc -c < "$root/launcher/flags.png" | tr -d ' ') bytes"
