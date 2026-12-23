#!/usr/bin/env python3
"""Compare a title's tracked executable identity with a real PS-X EXE.

Exit 0 means every declared fact matched, exit 1 means the image contradicted the manifest, and exit
2 means no valid comparison was possible. This is an executable-facts gate, not a boot gate.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import sys
from dataclasses import dataclass

ROOT = pathlib.Path(__file__).resolve().parent.parent
PSXPORT = ROOT / "external" / "psxport"
sys.path.insert(0, str(PSXPORT))
try:
    from tools.formats import psx_exe
except ImportError as exc:
    raise SystemExit(
        f"REFUSED: cannot import psxport's PS-X EXE loader from {PSXPORT}; "
        "run ./run.sh once to fetch it"
    ) from exc


class Refused(Exception):
    """The input cannot support the requested identity claim."""


@dataclass(frozen=True)
class Measurement:
    name: str
    size: int
    sha1: str
    sha256: str
    entry: int
    gp: int
    text_address: int
    text_size: int
    stack_address: int
    stack_offset: int
    markers: tuple[str, ...]


def parse_hex(value: object, field: str) -> int:
    if not isinstance(value, str):
        raise Refused(f"manifest field {field} must be a hexadecimal string")
    try:
        return int(value, 16)
    except ValueError as exc:
        raise Refused(f"manifest field {field} is not hexadecimal: {value!r}") from exc


def load_manifest(path: pathlib.Path) -> dict[str, object]:
    try:
        manifest = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise Refused(f"cannot read manifest {path}: {exc}") from exc
    required = {
        "title",
        "region",
        "serial",
        "executable",
        "file_size",
        "sha1",
        "sha256",
        "header",
        "region_markers",
    }
    missing = sorted(required - manifest.keys())
    if missing:
        raise Refused(f"manifest {path} is missing {', '.join(missing)}")
    return manifest


def measure(path: pathlib.Path, markers: list[str]) -> Measurement:
    try:
        data = path.read_bytes()
        image = psx_exe.load(str(path))
    except (OSError, ValueError) as exc:
        raise Refused(f"cannot read a valid executable from {path}: {exc}") from exc
    if image.text_size == 0 or not image.load <= image.entry < image.text_end:
        raise Refused(
            f"invalid PS-X EXE range: entry=0x{image.entry:08X}, "
            f"text=[0x{image.load:08X},0x{image.text_end:08X})"
        )
    found = tuple(marker for marker in markers if marker.encode("ascii") in data)
    return Measurement(
        path.name,
        len(data),
        hashlib.sha1(data).hexdigest(),
        hashlib.sha256(data).hexdigest(),
        image.entry,
        image.gp,
        image.load,
        image.text_size,
        image.sp_base,
        image.sp_off,
        found,
    )


def measure_manifest(path: pathlib.Path, manifest: dict[str, object]) -> Measurement:
    markers = manifest.get("region_markers")
    if not isinstance(markers, list) or not all(
        isinstance(marker, str) for marker in markers
    ):
        raise Refused("manifest field region_markers must be a string list")
    return measure(path, markers)


def expected(manifest: dict[str, object]) -> dict[str, object]:
    header = manifest["header"]
    markers = manifest["region_markers"]
    if not isinstance(header, dict):
        raise Refused("manifest field header must be an object")
    if (
        not isinstance(markers, list)
        or not markers
        or not all(isinstance(item, str) for item in markers)
    ):
        raise Refused("manifest field region_markers must be a non-empty string list")
    return {
        "name": manifest["executable"],
        "size": manifest["file_size"],
        "sha1": manifest["sha1"],
        "sha256": manifest["sha256"],
        "entry": parse_hex(header.get("entry"), "header.entry"),
        "gp": parse_hex(header.get("gp"), "header.gp"),
        "text_address": parse_hex(header.get("text_address"), "header.text_address"),
        "text_size": parse_hex(header.get("text_size"), "header.text_size"),
        "stack_address": parse_hex(header.get("stack_address"), "header.stack_address"),
        "stack_offset": parse_hex(header.get("stack_offset"), "header.stack_offset"),
        "markers": tuple(markers),
    }


def check(
    manifest: dict[str, object], path: pathlib.Path, verbose: bool = True
) -> list[str]:
    markers = manifest["region_markers"]
    if not isinstance(markers, list):
        raise Refused("manifest field region_markers must be a list")
    measured = measure_manifest(path, manifest)
    want = expected(manifest)
    actual = vars(measured)
    failures = [
        f"{field}: manifest={value!r}, executable={actual[field]!r}"
        for field, value in want.items()
        if value != actual[field]
    ]
    if verbose:
        print(
            f"measured {measured.name}: {measured.size} bytes, sha1={measured.sha1}, "
            f"sha256={measured.sha256}"
        )
        print(
            f"header: entry=0x{measured.entry:08X}, gp=0x{measured.gp:08X}, "
            f"text=[0x{measured.text_address:08X},"
            f"0x{measured.text_address + measured.text_size:08X}) ({measured.text_size} bytes), "
            f"stack=0x{measured.stack_address + measured.stack_offset:08X}"
        )
        print(f"region markers: {len(measured.markers)}/{len(markers)} found")
        if failures:
            for failure in failures:
                print(f"MISMATCH: {failure}")
        else:
            print(
                f"MATCH: {len(want)}/{len(want)} facts agree "
                f"for {manifest['title']} ({manifest['region']})"
            )
        print(
            "blind spot: executable facts only; this does not prove disc provenance, boot, gameplay, "
            "overlays, or any native implementation"
        )
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--title", default="crash1", help="directory below titles/ (default: crash1)"
    )
    parser.add_argument("--exe", type=pathlib.Path, help="path to the real executable")
    parser.add_argument("--check", action="store_true", help="compare executable to manifest")
    args = parser.parse_args()

    manifest_path = ROOT / "titles" / args.title / "executable.json"
    try:
        manifest = load_manifest(manifest_path)
        executable = args.exe or ROOT / "scratch" / "bin" / args.title / str(
            manifest["executable"]
        )
        return 1 if check(manifest, executable) else 0
    except (OSError, Refused) as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
