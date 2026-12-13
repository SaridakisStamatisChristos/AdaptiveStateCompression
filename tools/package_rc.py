"""Create/verify a deterministic installed ASC SDK ZIP (no network or publication)."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import sys
import zipfile

VERSION = "16.0.0-rc1"
MANIFEST = "SHA256SUMS"
METADATA = "RELEASE.json"

def digest(data):
    return hashlib.sha256(data).hexdigest()

def validate_name(name):
    p = PurePosixPath(name)
    if not name or p.is_absolute() or p.as_posix() != name or any(x in (".", "..") for x in p.parts) or "\\" in name or ":" in name or "\n" in name or "\r" in name:
        raise ValueError(f"unsafe archive path: {name!r}")

def validate_payload(files):
    for name in files:
        validate_name(name)
    required = {"include/asc/aa.hpp", "include/asc/diagram.hpp", "include/asc/asc.hpp"}
    if not required <= files.keys():
        raise ValueError("incomplete SDK headers")
    if not any(n.endswith("/cmake/ASC/ASCConfig.cmake") for n in files):
        raise ValueError("missing installed CMake package")
    if files.get("share/asc/VERSION") != (VERSION + "\n").encode():
        raise ValueError("incorrect installed VERSION")
    for name in ("README.md", "CHANGELOG.md", "CITATION.cff", "THIRD_PARTY_NOTICES.md", "LICENSE-STATUS.md", "V16-RC1-RELEASE.md", "LICENSE"):
        if "share/asc/" + name not in files:
            raise ValueError("missing installed documentation: " + name)
    if not files["share/asc/LICENSE"].startswith(b"MIT License"):
        raise ValueError("missing MIT license text")
    for name in files:
        if not (name.startswith("include/") or "/cmake/ASC/" in name or name.startswith("share/asc/")):
            raise ValueError("unexpected installed file: " + name)

def make(stage, output, commit):
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ValueError("expected full Git commit SHA")
    stage = stage.resolve()
    output = output.resolve()
    if not stage.is_dir() or output == stage or stage in output.parents:
        raise ValueError("invalid stage or output location")
    files = {}
    for p in stage.rglob("*"):
        if p.is_symlink():
            raise ValueError("symlink in SDK stage: " + str(p))
        if p.is_file():
            files[p.relative_to(stage).as_posix()] = p.read_bytes()
        elif not p.is_dir():
            raise ValueError("unsupported stage entry: " + str(p))
    validate_payload(files)
    files[METADATA] = (json.dumps({"version": VERSION, "source_commit": commit, "kind": "installed-header-sdk"}, sort_keys=True, indent=2) + "\n").encode()
    files[MANIFEST] = "".join(f"{digest(data)}  {name}\n" for name, data in sorted(files.items())).encode()
    with zipfile.ZipFile(output, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    verify(output)
    print(f"{digest(output.read_bytes())}  {output.name}")

def verify(path):
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        if len(set(names)) != len(names):
            raise ValueError("duplicate archive member")
        for name in names:
            validate_name(name)
        files = {name: z.read(name) for name in names}
    raw = files.pop(MANIFEST)
    wanted = "".join(f"{digest(data)}  {name}\n" for name, data in sorted(files.items())).encode()
    if raw != wanted:
        raise ValueError("manifest mismatch")
    meta = json.loads(files.pop(METADATA))
    if meta.get("version") != VERSION or meta.get("kind") != "installed-header-sdk" or not re.fullmatch(r"[0-9a-f]{40}", meta.get("source_commit", "")):
        raise ValueError("invalid release metadata")
    validate_payload(files)
    print(f"Verified {len(files)} SDK payload files, {meta['version']}, {meta['source_commit']}")

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("stage", type=Path, nargs="?")
    p.add_argument("output", type=Path, nargs="?")
    p.add_argument("--commit")
    p.add_argument("--verify", type=Path)
    a = p.parse_args()
    if a.verify and not (a.stage or a.output or a.commit):
        verify(a.verify)
    elif a.stage and a.output and a.commit and not a.verify:
        make(a.stage, a.output, a.commit)
    else:
        p.error("provide stage, output and --commit, or --verify ZIP")

if __name__ == "__main__":
    main()
