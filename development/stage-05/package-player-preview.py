#!/usr/bin/env python3
"""Build a local-only player preview ZIP; never publish a catalogue or admin UI."""
import argparse
import hashlib
import io
from pathlib import Path
import zipfile

PLAYER_FILES = ("index.html", "builder.css", "builder.mjs", "catalogue.mjs")
SOURCE = Path(__file__).resolve().parent / "builder"


def preview_bytes(source: Path) -> bytes:
    """Exact allowlist; no recursive copies, symlinks, manifest or private data."""
    if source.is_symlink() or not source.is_dir():
        raise ValueError("Expected a regular builder source directory")
    data = {}
    for name in PLAYER_FILES:
        path = source / name
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Missing or non-regular preview asset: {name}")
        data[name] = path.read_bytes()
    result = io.BytesIO()
    with zipfile.ZipFile(result, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for name, content in data.items():
            info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, content, compress_type=zipfile.ZIP_DEFLATED)
    return result.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="New .zip path; must not exist")
    args = parser.parse_args()
    if args.output.suffix.lower() != ".zip":
        parser.error("Output must be a .zip file")
    try:
        payload = preview_bytes(SOURCE)
        # Exclusive creation: do not replace an existing archive or follow its link.
        with args.output.open("xb") as target:
            target.write(payload)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"Preview packaging refused: {exc}\n")
    print(f"Development-only preview: {args.output}")
    print(f"SHA256: {hashlib.sha256(payload).hexdigest()}")
    print("No catalogue, admin editor, publication or enrollment authority included.")


if __name__ == "__main__":
    main()
