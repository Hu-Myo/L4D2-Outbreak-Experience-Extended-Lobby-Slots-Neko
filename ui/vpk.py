"""Read verified VPK entries and write deterministic single-file VPK v1 archives."""

from __future__ import annotations

import argparse
from collections.abc import Callable, Iterable, Mapping
from contextlib import ExitStack
import io
from pathlib import Path
import struct
import sys
import zlib


SIGNATURE = 0x55AA1234
EMBEDDED = 0x7FFF
HEADER = struct.Struct("<III")
V2_SECTIONS = struct.Struct("<IIII")
ENTRY = struct.Struct("<IHHIIH")


def normalize_path(path: str) -> str:
    """Use lower-case forward slash paths relative to the VPK root."""
    path = path.replace("\\", "/").lower()
    if ":" in path or "\0" in path or any(part in ("", ".", "..", " ") for part in path.split("/")):
        raise ValueError(f"Invalid VPK entry path: {path!r}")
    return path


def _read_exact(stream, size: int, label: str) -> bytes:
    data = stream.read(size)
    if len(data) != size:
        raise ValueError(f"Truncated {label}")
    return data


def _stream_size(stream) -> int:
    previous = stream.tell()
    size = stream.seek(0, io.SEEK_END)
    stream.seek(previous)
    return size


def _entries(tree: bytes):
    position = 0

    def string() -> str:
        nonlocal position
        end = tree.find(b"\0", position)
        if end < 0:
            raise ValueError("Unterminated VPK directory string")
        # Stock packs can contain legacy byte names beside ordinary UTF-8.
        value = tree[position:end].decode("utf-8", errors="surrogateescape")
        position = end + 1
        return value

    while extension := string():
        while directory := string():
            while name := string():
                if position + ENTRY.size > len(tree):
                    raise ValueError("Truncated VPK directory entry")
                crc, preload_size, archive, offset, length, terminator = ENTRY.unpack_from(tree, position)
                position += ENTRY.size
                if terminator != 0xFFFF or position + preload_size > len(tree):
                    raise ValueError("Invalid VPK entry terminator or preload length")
                preload = tree[position:position + preload_size]
                position += preload_size
                prefix = "" if directory == " " else directory + "/"
                suffix = "" if extension == " " else "." + extension
                yield normalize_path(prefix + name + suffix), crc, preload, archive, offset, length
    if position != len(tree):
        raise ValueError("Trailing bytes after VPK directory terminator")


def read_vpk(
    source: str | Path | bytes,
    *,
    names: Iterable[str] | Callable[[str], bool] | None = None,
) -> dict[str, bytes]:
    """Read embedded or split VPK v1/v2 entries, verifying each returned CRC.

    A path collection or predicate limits payload reads to matching normalized
    names. Missing paths are omitted. Bytes input supports embedded entries.
    """
    path = None if isinstance(source, bytes) else Path(source)
    if callable(names):
        matches = names
    elif names is None:
        matches = None
    else:
        matches = {normalize_path(item) for item in names}.__contains__
    result: dict[str, bytes] = {}
    seen: set[str] = set()
    with ExitStack() as stack:
        directory = stack.enter_context(io.BytesIO(source) if path is None else path.open("rb"))
        size = _stream_size(directory)
        signature, version, tree_size = HEADER.unpack(_read_exact(directory, HEADER.size, "VPK header"))
        if signature != SIGNATURE or version not in (1, 2):
            raise ValueError("Expected VPK signature and version 1 or 2")
        sections = None
        if version == 2:
            sections = V2_SECTIONS.unpack(_read_exact(directory, V2_SECTIONS.size, "VPK v2 sections"))
        embedded_start = directory.tell() + tree_size
        if embedded_start > size or (sections is not None and embedded_start + sum(sections) != size):
            raise ValueError("VPK directory or data section extends outside the declared file")
        embedded_size = size - embedded_start if sections is None else sections[0]
        tree = _read_exact(directory, tree_size, "VPK directory tree")

        archives = {}
        for name, crc, preload, archive, offset, length in _entries(tree):
            if name in seen:
                raise ValueError(f"Duplicate VPK entry: {name}")
            seen.add(name)
            if matches is not None and not matches(name):
                continue
            payload = preload
            if length:
                if archive == EMBEDDED:
                    stream, limit, start = directory, embedded_size, embedded_start
                else:
                    if path is None:
                        raise ValueError(f"Split VPK entry requires an archive path: {name}")
                    if archive not in archives:
                        stem = path.stem[:-4] if path.stem.lower().endswith("_dir") else path.stem
                        archive_path = path.with_name(f"{stem}_{archive:03d}{path.suffix}")
                        stream = stack.enter_context(archive_path.open("rb"))
                        archives[archive] = stream, _stream_size(stream)
                    stream, limit = archives[archive]
                    start = 0
                if offset + length > limit:
                    raise ValueError(f"VPK payload outside its data section: {name}")
                stream.seek(start + offset)
                payload += _read_exact(stream, length, f"VPK payload {name}")
            if zlib.crc32(payload) != crc:
                raise ValueError(f"VPK CRC mismatch: {name}")
            result[name] = payload
    return result


def write_vpk(entries: Mapping[str, bytes]) -> bytes:
    """Return a single-file VPK v1 with the supplied normalized entry paths."""
    groups: dict[str, dict[str, dict[str, bytes]]] = {}
    seen: set[str] = set()
    for path, payload in entries.items():
        normalized = normalize_path(path)
        if normalized in seen:
            raise ValueError(f"Duplicate normalized VPK entry: {normalized}")
        seen.add(normalized)
        if not isinstance(payload, bytes):
            raise TypeError(f"VPK entry must be bytes: {path}")
        directory, _, leaf = normalized.rpartition("/")
        name, _, extension = leaf.rpartition(".")
        if not name or not extension:
            name, extension = leaf, " "
        groups.setdefault(extension, {}).setdefault(directory or " ", {})[name] = payload

    tree = bytearray()
    data = bytearray()

    def append_string(value: str):
        tree.extend(value.encode("utf-8", errors="surrogateescape"))
        tree.append(0)

    for extension, directories in sorted(groups.items()):
        append_string(extension)
        for directory, files in sorted(directories.items()):
            append_string(directory)
            for name, payload in sorted(files.items()):
                append_string(name)
                tree.extend(ENTRY.pack(zlib.crc32(payload), 0, EMBEDDED, len(data), len(payload), 0xFFFF))
                data.extend(payload)
            tree.append(0)
        tree.append(0)
    tree.append(0)
    return HEADER.pack(SIGNATURE, 1, len(tree)) + tree + data


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    try:
        entries = read_vpk(args.archive)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{args.archive}: {error}\n")
    encoding = sys.stdout.encoding or "utf-8"
    for path, payload in sorted(entries.items()):
        displayed = path.encode(encoding, errors="backslashreplace").decode(encoding)
        print(f"{zlib.crc32(payload):08x}  {len(payload):>10}  {displayed}")
    print(f"{len(entries)} entries verified")


if __name__ == "__main__":
    main()
