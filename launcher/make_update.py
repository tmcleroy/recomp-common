#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
"""A release's archive for one system, and the manifest its launchers update from (src/update.h).

    make_update.py TOP ARCHIVE --platform macos --version 0.5.0

TOP is the folder players get: the app on macOS, else the folder the download unpacks to. ARCHIVE is made of it, a .zip or a
.tar.gz by its name, and update-<platform>.txt beside it, of the third kind: it says where in the archive each file is, so a
launcher downloads only the files that changed. Both are uploaded to the release.

In a .tar.gz each file's bytes are a gzip member of their own (any tar unpacks it). The same files give the same archive.
Refused: a link (an update could not make it), a name an update would not take, an archive GitHub would not (2 GiB).
"""
import argparse
import concurrent.futures
import hashlib
import os
import pathlib
import struct
import sys
import tarfile
import zlib

LIMIT = 2 * 1024**3
DOS_DATE = (2000 - 1980) << 9 | 1 << 5 | 1  # (1 January 2000: the archive says nothing of when it was made)
UNIX_DATE = 946684800
PLATFORMS = ("macos", "linux-x86_64", "linux-arm64", "windows-x64")


def pack(path):
    data = path.read_bytes()
    squeeze = zlib.compressobj(9, zlib.DEFLATED, -15)
    return data, squeeze.compress(data) + squeeze.flush()


class Zip:
    def __init__(self, out):
        self.out, self.central, self.count = out, b"", 0

    def add(self, name, data, packed, executable):
        raw, at = name.encode(), self.out.tell()
        # (0x800: the name is UTF-8; method 8: deflate)
        same = struct.pack("<HHHHHIIIHH", 20, 0x800, 8, 0, DOS_DATE, zlib.crc32(data), len(packed), len(data), len(raw), 0)
        self.out.write(b"PK\3\4" + same + raw)
        offset = self.out.tell()
        self.out.write(packed)
        mode = 0o100755 if executable else 0o100644
        self.central += b"PK\1\2" + struct.pack("<H", 3 << 8 | 20) + same + struct.pack("<HHHII", 0, 0, 0, mode << 16, at) + raw
        self.count += 1
        return offset

    def end(self):
        at = self.out.tell()
        self.out.write(self.central + b"PK\5\6" + struct.pack("<HHHHIIH", 0, 0, self.count, self.count, len(self.central), at, 0))


class TarGz:
    HEAD = b"\x1f\x8b\x08\0\0\0\0\0\2\xff"

    def __init__(self, out):
        self.out, self.padding = out, b""

    def member(self, data, packed=None):
        if packed is None:
            squeeze = zlib.compressobj(9, zlib.DEFLATED, -15)
            packed = squeeze.compress(data) + squeeze.flush()
        self.out.write(self.HEAD)
        offset = self.out.tell()
        self.out.write(packed + struct.pack("<II", zlib.crc32(data), len(data) & 0xFFFFFFFF))
        return offset

    def add(self, name, data, packed, executable):
        info = tarfile.TarInfo(name)
        info.size, info.mtime, info.mode = len(data), UNIX_DATE, 0o755 if executable else 0o644
        self.member(self.padding + info.tobuf(tarfile.GNU_FORMAT))
        self.padding = b"\0" * (-len(data) % 512)
        return self.member(data, packed)

    def end(self):
        self.member(self.padding + b"\0" * 1024)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("top", type=pathlib.Path)
    parser.add_argument("archive", type=pathlib.Path)
    parser.add_argument("--platform", required=True, choices=PLATFORMS)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()
    top, archive = args.top.resolve(), args.archive
    kind = Zip if archive.name.endswith(".zip") else TarGz if archive.name.endswith(".tar.gz") else None
    if not kind:
        sys.exit("make_update: the archive is a .zip or a .tar.gz")
    if kind is TarGz and args.platform in ("macos", "windows-x64") or kind is Zip and args.platform.startswith("linux"):
        sys.exit("make_update: a launcher unpacks a .zip on macOS and Windows, a .tar.gz on Linux")
    paths = []
    for folder, folders, files in os.walk(top):
        for name in folders + files:
            path = pathlib.Path(folder, name)
            if path.is_symlink():
                sys.exit(f"make_update: {path} is a link, which an update can't make")
        paths += [pathlib.Path(folder, name) for name in files]
    names = {path: path.relative_to(top).as_posix() for path in paths}
    paths.sort(key=names.get)
    for name in [top.name, *names.values()]:
        if any(c in name for c in "\\:\n\r") or name != name.strip():
            sys.exit(f"make_update: an update would not take the name {name!r}")
    if not paths:
        sys.exit(f"make_update: nothing in {top}")
    lines = []
    archive.parent.mkdir(parents=True, exist_ok=True)
    jobs = int(os.environ.get("JOBS", "3"))
    with open(archive, "wb") as out, concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        writer = kind(out)
        # (a few files ahead of the one being written, not all of them in memory)
        ahead, rest = [], iter(paths)
        for path in rest:
            ahead.append((path, pool.submit(pack, path)))
            if len(ahead) < jobs * 2:
                continue
            lines.append(one(writer, names, *ahead.pop(0)))
        for path, job in ahead:
            lines.append(one(writer, names, path, job))
        writer.end()
    size = archive.stat().st_size
    if size >= LIMIT:
        sys.exit(f"make_update: {archive.name} is {size} bytes; GitHub takes less than {LIMIT}")
    with open(archive, "rb") as made:
        whole = hashlib.file_digest(made, "sha256").hexdigest()
    manifest = archive.parent / f"update-{args.platform}.txt"
    manifest.write_text(f"recomp-update 3\nversion {args.version}\narchive {whole} {size} {archive.name}\ntop {top.name}\n" + "".join(lines),
                        encoding="utf-8", newline="\n")
    print(f"made {archive} ({size / 1e6:.1f} MB) and {manifest} ({len(lines)} files)")


def one(writer, names, path, job):
    data, packed = job.result()
    executable = os.access(path, os.X_OK)
    offset = writer.add(f"{path_top(path, names)}/{names[path]}", data, packed, executable)
    return f"file {hashlib.sha256(data).hexdigest()} {len(data)} {'x' if executable else '-'} {offset} {len(packed)} {names[path]}\n"


def path_top(path, names):
    return path.parents[names[path].count("/")].name


if __name__ == "__main__":
    main()
