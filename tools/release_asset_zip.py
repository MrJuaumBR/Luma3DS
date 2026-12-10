#!/usr/bin/env python3
"""
Package the Luma3DS-Enhanced boot.firm into a release-ready ZIP
with SHA-256 (plus SHA-1, MD5) checksums for GitHub Releases.

Usage:
    python tools/release_asset_zip.py
    python tools/release_asset_zip.py --version v1.2.0
    python tools/release_asset_zip.py --firm path/to/boot.firm --output dist/

Outputs (in dist/ by default):
    Luma3DS-Enhanced-<version>.zip         
    Luma3DS-Enhanced-<version>.zip.sha256  
    Luma3DS-Enhanced-<version>.zip.sha1
    Luma3DS-Enhanced-<version>.zip.md5

Inside the zip:
    Luma3DS-Enhanced-<version>/boot.firm
    Luma3DS-Enhanced-<version>/SHA256SUMS.txt
    Luma3DS-Enhanced-<version>/README.txt
"""

import argparse
import hashlib
import re
import subprocess
import sys
import zipfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parent

PROJECT_NAME = "Luma3DS-Enhanced"
DEFAULT_FIRM = REPO_ROOT / "boot.firm"
DEFAULT_OUTPUT = REPO_ROOT / "dist"

# --------------------------------------------------------------------------- #
# helpers
# --------------------------------------------------------------------------- #

def _run_git(args):
    try:
        return subprocess.run(
            ["git", *args],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
            check=True,
        ).stdout.strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        return None


def detect_version():
    """Try git describe tag, then short commit, then fallback."""
    tag = _run_git(["describe", "--tags", "--abbrev=0"])
    if tag:
        return tag
    commit = _run_git(["rev-parse", "--short", "HEAD"])
    if commit:
        return f"dev-{commit}"
    return "dev"


def detect_github_repo():
    url = _run_git(["remote", "get-url", "origin"])
    if not url:
        return None
    if url.startswith("https://github.com/"):
        return url[len("https://github.com/"):].removesuffix(".git")
    if url.startswith("git@github.com:"):
        return url[len("git@github.com:"):].removesuffix(".git")
    return None


def sanitize_version(v):
    """Strip characters that are bad for filenames/tags."""
    return re.sub(r"[^A-Za-z0-9._-]", "_", v).strip("_") or "dev"


def hash_file(path, algorithm):
    h = hashlib.new(algorithm)
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def format_size(num_bytes):
    if num_bytes < 1024:
        return f"{num_bytes} B"
    for unit in ("KiB", "MiB", "GiB"):
        num_bytes /= 1024.0
        if num_bytes < 1024.0:
            return f"{num_bytes:.2f} {unit}"
    return f"{num_bytes:.2f} TiB"


def build_readme(version, size, sha256):
    return (
        f"{PROJECT_NAME} {version}\n"
        f"{'=' * 60}\n"
        f"\n"
        f"Installation:\n"
        f"  1. Copy boot.firm to the root of your SD card\n"
        f"     (overwrite the existing boot.firm).\n"
        f"  2. Insert the SD card into your 3DS and power on.\n"
        f"\n"
        f"If you have a custom Luma3DS fork already installed,\n"
        f"make a backup of your current boot.firm first.\n"
        f"\n"
        f"Verification:\n"
        f"  Size:    {size} bytes ({format_size(size)})\n"
        f"  SHA-256: {sha256}\n"
        f"\n"
        f"Report issues on the project's GitHub repository.\n"
    )


# --------------------------------------------------------------------------- #
# main
# --------------------------------------------------------------------------- #

def main():
    parser = argparse.ArgumentParser(
        description=f"Package {PROJECT_NAME} boot.firm into a release ZIP."
    )
    parser.add_argument(
        "--firm",
        default=str(DEFAULT_FIRM),
        help=f"path to boot.firm (default: {DEFAULT_FIRM})",
    )
    parser.add_argument(
        "--output",
        default=str(DEFAULT_OUTPUT),
        help=f"output directory (default: {DEFAULT_OUTPUT})",
    )
    parser.add_argument(
        "--version",
        default=None,
        help="release version string (default: auto-detect from git)",
    )
    parser.add_argument(
        "--no-folder",
        action="store_true",
        help="put boot.firm at the zip root instead of inside a versioned folder",
    )
    args = parser.parse_args()

    # --- validate input ----------------------------------------------------
    firm_path = Path(args.firm).resolve()
    if not firm_path.is_file():
        print(
            f"error: {firm_path} not found.\n"
            f"       Run `make` in the repo root first to produce boot.firm.",
            file=sys.stderr,
        )
        return 1
    if firm_path.stat().st_size == 0:
        print(f"error: {firm_path} is empty.", file=sys.stderr)
        return 1

    version = sanitize_version(args.version or detect_version())
    output_dir = Path(args.output).resolve()
    output_dir.mkdir(parents=True, exist_ok=True)

    zip_name = f"{PROJECT_NAME}-{version}.zip"
    zip_path = output_dir / zip_name

    # --- checksums ---------------------------------------------------------
    sha256 = hash_file(firm_path, "sha256")
    sha1 = hash_file(firm_path, "sha1")
    md5 = hash_file(firm_path, "md5")
    size = firm_path.stat().st_size

    sha256sums = (
        f"{sha256}  boot.firm\n"
        f"\n"
        f"# {PROJECT_NAME} {version}\n"
        f"# Generated by tools/release_asset_zip.py\n"
        f"#\n"
        f"# sha1:   {sha1}\n"
        f"# md5:    {md5}\n"
        f"# size:   {size} bytes ({format_size(size)})\n"
    )

    readme = build_readme(version, size, sha256)

    # --- build the zip -----------------------------------------------------
    arc_root = "" if args.no_folder else f"{PROJECT_NAME}-{version}/"

    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        zf.write(firm_path, arc_root + "boot.firm")
        zf.writestr(arc_root + "SHA256SUMS.txt", sha256sums)
        zf.writestr(arc_root + "README.txt", readme)

    zip_size = zip_path.stat().st_size
    zip_sha256 = hash_file(zip_path, "sha256")
    zip_sha1 = hash_file(zip_path, "sha1")
    zip_md5 = hash_file(zip_path, "md5")

    # --- write sidecar checksum files --------------------------------------
    (output_dir / f"{zip_name}.sha256").write_text(f"{zip_sha256}  {zip_name}\n")
    (output_dir / f"{zip_name}.sha1").write_text(f"{zip_sha1}  {zip_name}\n")
    (output_dir / f"{zip_name}.md5").write_text(f"{zip_md5}  {zip_name}\n")

    # --- report ------------------------------------------------------------
    line = "=" * 62
    print(line)
    print(f"  {PROJECT_NAME} {version}")
    print(line)
    print(f"  Source firmware:  {firm_path}")
    print(f"  Size:             {size} bytes ({format_size(size)})")
    print()
    print(f"  boot.firm SHA-256: {sha256}")
    print(f"  boot.firm SHA-1:   {sha1}")
    print(f"  boot.firm MD5:     {md5}")
    print()
    print(f"  ZIP:              {zip_path}")
    print(f"  ZIP size:         {format_size(zip_size)} ({zip_size} bytes)")
    print(f"  ZIP SHA-256:      {zip_sha256}")
    print()
    print(line)
    print("  Files to upload to the GitHub Release:")
    print(line)
    print(f"    {zip_path.name}")
    print(f"    {zip_path.name}.sha256")
    print()

    repo = detect_github_repo()
    if repo:
        print(f"  Create a release:  https://github.com/{repo}/releases/new")
    else:
        print("  Create a release:  https://github.com/<owner>/<repo>/releases/new")
    print(f"  Suggested tag:     {version}")
    print()

    return 0


if __name__ == "__main__":
    sys.exit(main())