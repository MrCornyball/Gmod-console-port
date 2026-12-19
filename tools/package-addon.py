#!/usr/bin/env python3
"""Build a bounded SBOXADD1 package from an addon content directory."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import struct
import sys

MAX_FILE = 32 * 1024 * 1024
MAX_PACKAGE = 128 * 1024 * 1024
MAX_FILES = 256
MAX_MANIFEST = 64 * 1024
ALLOWED = {".lua", ".json", ".txt", ".png", ".jpg", ".jpeg", ".vmt",
           ".vtf", ".mdl", ".vtx", ".vvd", ".phy", ".wav", ".ogg",
           ".mp3", ".bsp"}

def fail(message):
    raise ValueError(message)

def u16(value):
    return struct.pack("<H", value)

def u32(value):
    return struct.pack("<I", value)

def collect(root):
    files = []
    total = 0
    for current, dirs, names in os.walk(root, followlinks=False):
        current_path = Path(current)
        for name in list(dirs):
            if (current_path / name).is_symlink():
                fail("symlinked directories are not allowed")
        for name in names:
            full = current_path / name
            if full.is_symlink() or not full.is_file():
                fail("symlinks and non-regular files are not allowed")
            rel = full.relative_to(root).as_posix()
            if rel == "addon.manifest":
                continue
            if len(rel.encode("utf-8")) > 240 or rel.startswith("/") or any(
                part in ("", ".", "..") for part in rel.split("/")
            ) or "\\" in rel or ":" in rel:
                fail("unsafe addon path: " + rel)
            if full.suffix.lower() not in ALLOWED:
                fail("unsupported addon file extension: " + rel)
            size = full.stat().st_size
            if size <= 0 or size > MAX_FILE:
                fail("addon file is empty or exceeds 32 MiB: " + rel)
            total += size
            if total > MAX_PACKAGE:
                fail("addon exceeds 128 MiB total payload size")
            data = full.read_bytes()
            if len(data) != size:
                fail("file changed while being packaged: " + rel)
            files.append((rel, data, hashlib.sha256(data).hexdigest()))
            if len(files) > MAX_FILES:
                fail("addon contains more than 256 files")
    files.sort(key=lambda entry: entry[0])
    if not files:
        fail("addon folder contains no supported payload files")
    return files

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--id", required=True)
    parser.add_argument("--name", required=True)
    parser.add_argument("--author", required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--api-version", type=int, default=1)
    parser.add_argument("--input-dir", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    if not re.fullmatch(r"[a-z0-9][a-z0-9_.-]{0,95}", args.id):
        fail("invalid addon ID")
    if not re.fullmatch(r"(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)", args.version):
        fail("version must be numeric major.minor.patch")
    if not args.name or len(args.name) > 128 or "\\n" in args.name or "\\r" in args.name:
        fail("invalid addon name")
    if not args.author or len(args.author) > 96 or "\\n" in args.author or "\\r" in args.author:
        fail("invalid addon author")
    if args.api_version < 0 or args.api_version > 0xffffffff:
        fail("invalid API version")
    root = args.input_dir.resolve(strict=True)
    if not root.is_dir():
        fail("input path must be a directory")

    files = collect(root)
    lines = [
        "id=" + args.id,
        "name=" + args.name,
        "author=" + args.author,
        "version=" + args.version,
        "format_version=1",
        "game_api_version=" + str(args.api_version),
    ]
    for rel, data, digest in files:
        lines.append("file=" + rel + "|" + digest + "|" + str(len(data)))
    manifest = ("\\n".join(lines) + "\\n").encode("utf-8")
    if len(manifest) > MAX_MANIFEST:
        fail("manifest exceeds 64 KiB")

    archive = bytearray(b"SBOXADD1")
    archive += u32(len(manifest))
    archive += manifest
    archive += u32(len(files))
    for rel, data, _digest in files:
        path = rel.encode("utf-8")
        if len(path) > 0xffff:
            fail("payload path is too long")
        archive += u16(len(path))
        archive += path
        archive += u32(len(data))
        archive += data

    # Keep framing overhead within the parser's hard archive limit.
    max_archive = MAX_PACKAGE + MAX_MANIFEST + MAX_FILES * 246 + 20
    if len(archive) > max_archive:
        fail("archive exceeds the maximum package size")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(archive)
    print("Created", args.output, "with", len(files), "payload files and", len(archive), "bytes.")

if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as exc:
        print("package-addon:", exc, file=sys.stderr)
        sys.exit(2)
