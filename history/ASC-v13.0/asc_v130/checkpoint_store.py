#!/usr/bin/env python3
"""Optional local content-addressed persistence for ASC v13 multiroot checkpoints.

The embedded digest detects accidental corruption and identifies the payload.
It does NOT authenticate a writer, certify a graph, or bind it to input weights.
The C++ trusted restore API performs structural validation separately.
"""
from __future__ import annotations

import argparse
import hashlib
import hmac
import os
from pathlib import Path
import re
import struct
import tempfile

MAGIC = 0x31504B43435341
MAX_NODES = 262144
MAX_ROOTS = 256
MAX_BYTES = 24 + 12 * (MAX_NODES - 2) + 4 * MAX_ROOTS + 32


def read_bounded(path: Path) -> bytes:
    with path.open("rb") as f:
        data = f.read(MAX_BYTES + 1)
    if len(data) > MAX_BYTES:
        raise ValueError("checkpoint exceeds format size limit")
    return data


def address(data: bytes) -> str:
    if not 60 <= len(data) <= MAX_BYTES:
        raise ValueError("invalid checkpoint length")
    tag, nodes, roots = struct.unpack_from("<QQQ", data)
    if tag != MAGIC or not 2 <= nodes <= MAX_NODES or not 1 <= roots <= MAX_ROOTS:
        raise ValueError("invalid checkpoint header")
    if len(data) != 24 + 12 * (nodes - 2) + 4 * roots + 32:
        raise ValueError("checkpoint length/header mismatch")
    digest = hashlib.sha256(data[:-32]).digest()
    if not hmac.compare_digest(digest, data[-32:]):
        raise ValueError("checkpoint checksum mismatch")
    return digest.hex()


def object_path(directory: Path, key: str) -> Path:
    if re.fullmatch(r"[0-9a-f]{64}", key) is None:
        raise ValueError("expected a lowercase SHA-256 content address")
    return directory / (key + ".ascchk")


def atomic_create(path: Path, data: bytes) -> None:
    # A same-directory temporary file plus an exclusive hard link publishes
    # the complete object without replacing an existing object. A local
    # filesystem supporting hard links is required. No cross-host locking.
    fd, name = tempfile.mkstemp(prefix=".asc-", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        os.link(name, path)
        if os.name == "posix":
            flags = os.O_RDONLY | getattr(os, "O_DIRECTORY", 0)
            dfd = os.open(path.parent, flags)
            try:
                os.fsync(dfd)
            finally:
                os.close(dfd)
    finally:
        Path(name).unlink(missing_ok=True)


def put(directory: Path, data: bytes) -> str:
    key = address(data)
    directory.mkdir(parents=True, exist_ok=True)
    path = object_path(directory, key)
    try:
        atomic_create(path, data)
    except FileExistsError:
        # Do not silently overwrite corruption or a conflicting object.
        existing = read_bounded(path)
        if address(existing) != key or existing != data:
            raise ValueError("existing object is corrupt or conflicting")
    return key


def get(directory: Path, key: str) -> bytes:
    data = read_bounded(object_path(directory, key))
    if address(data) != key:
        raise ValueError("object name/content address mismatch")
    return data


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    for cmd in ("put", "get", "verify"):
        q = sub.add_parser(cmd)
        q.add_argument("directory", type=Path)
        if cmd == "put":
            q.add_argument("checkpoint", type=Path)
        else:
            q.add_argument("address")
            if cmd == "get":
                q.add_argument("output", type=Path)
    args = p.parse_args()
    try:
        if args.command == "put":
            print(put(args.directory, read_bounded(args.checkpoint)))
        else:
            data = get(args.directory, args.address)
            if args.command == "get":
                atomic_create(args.output, data)
            print(args.address)
    except (OSError, ValueError) as exc:
        p.exit(1, f"ASC checkpoint store: {exc}\n")


if __name__ == "__main__":
    main()
