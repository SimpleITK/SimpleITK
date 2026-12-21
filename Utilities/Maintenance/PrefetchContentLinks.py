#!/usr/bin/env python
# =========================================================================
#
#  Copyright NumFOCUS
#
#  Licensed under the Apache License, Version 2.0 (the "License");
#  you may not use this file except in compliance with the License.
#  You may obtain a copy of the License at
#
#         http://www.apache.org/licenses/LICENSE-2.0.txt
#
#  Unless required by applicable law or agreed to in writing, software
#  distributed under the License is distributed on an "AS IS" BASIS,
#  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
#  See the License for the specific language governing permissions and
#  limitations under the License.
#
# =========================================================================
"""Fetch every ``*.sha512`` content link in the repository into an
ExternalData object store, so a complete store can be saved to the CI cache.

Objects are laid out as ``<store>/SHA512/<hash>``, the layout CMake's
ExternalData module reads. Every object is hashed before it is accepted
because ExternalData trusts anything already in the store.

The exit status is non-zero unless every referenced object is present and
verified, so it can gate saving the cache.

Uses only the Python standard library, plus curl for the transfers.
"""

import argparse
import asyncio
import hashlib
import os
import re
import subprocess
import sys
import time
from pathlib import Path

# Keep in sync with ExternalData_URL_TEMPLATES in CMake/sitkExternalData.cmake.
URL_TEMPLATES = (
    "https://simpleitk.s3.amazonaws.com/public/SHA512/{hash}",
    "https://simpleitk.org/SimpleITKExternalData/SHA512/{hash}",
    "https://data.kitware.com:443/api/v1/file/hashsum/SHA512/{hash}/download",
    "https://insightsoftwareconsortium.github.io/ITKTestingData/SHA512/{hash}",
    "https://itk.org/files/ExternalData/SHA512/{hash}",
)

SHA512_HEX = re.compile(r"[0-9a-f]{128}")
CONNECT_TIMEOUT_SECONDS = 15
TRANSFER_TIMEOUT_SECONDS = 120
CHUNK_BYTES = 1 << 20


def collect_hashes(repo_root: Path) -> dict[str, list[Path]]:
    """Map each hash to the tracked content links that reference it."""
    listing = subprocess.run(
        ["git", "-C", str(repo_root), "ls-files", "-z", "--", "*.sha512"],
        capture_output=True,
        check=True,
    ).stdout
    hashes: dict[str, list[Path]] = {}
    for name in filter(None, listing.decode().split("\0")):
        link = repo_root / name
        value = link.read_text().strip()
        if not SHA512_HEX.fullmatch(value):
            raise SystemExit(f"error: {name} does not contain a SHA512 hash")
        hashes.setdefault(value, []).append(link)
    return hashes


def sha512_of(path: Path) -> str:
    digest = hashlib.sha512()
    with path.open("rb") as f:
        while chunk := f.read(CHUNK_BYTES):
            digest.update(chunk)
    return digest.hexdigest()


async def download(url: str, part: Path) -> str | None:
    """Download url to part with curl; returns an error message or None."""
    # curl keeps TLS verification in the system trust store and restricts
    # redirects to https.
    process = await asyncio.create_subprocess_exec(
        "curl",
        "--silent",
        "--show-error",
        "--fail",
        "--location",
        "--proto",
        "=https",
        "--connect-timeout",
        str(CONNECT_TIMEOUT_SECONDS),
        "--max-time",
        str(TRANSFER_TIMEOUT_SECONDS),
        "--user-agent",
        "sitk-ci-prefetch/1",
        "--output",
        str(part),
        "--",
        url,
        stdin=asyncio.subprocess.DEVNULL,
        stdout=asyncio.subprocess.DEVNULL,
        stderr=asyncio.subprocess.PIPE,
    )
    try:
        _, stderr = await process.communicate()
    except asyncio.CancelledError:
        # Do not leave an orphaned curl writing to the partial file.
        process.kill()
        await process.wait()
        raise
    if process.returncode != 0:
        return (
            f"curl exit {process.returncode}: {stderr.decode(errors='replace').strip()}"
        )
    return None


async def fetch_object(hash_value: str, dest: Path) -> str | None:
    """Fetch one object trying each mirror; returns an error message or None."""
    if dest.is_file() and await asyncio.to_thread(sha512_of, dest) == hash_value:
        return None
    dest.unlink(missing_ok=True)

    # A partial file must never carry the final name.
    part = dest.with_name(dest.name + ".part")
    last_error = "no URL templates"
    for template in URL_TEMPLATES:
        url = template.format(hash=hash_value)
        error = await download(url, part)
        if error:
            last_error = f"{url}: {error}"
        elif await asyncio.to_thread(sha512_of, part) != hash_value:
            last_error = f"{url}: hash mismatch"
        else:
            part.replace(dest)
            return None
    part.unlink(missing_ok=True)
    return last_error


async def fetch_all(hashes: list[str], object_dir: Path, jobs: int) -> dict[str, str]:
    """Fetch all objects concurrently; returns {hash: error} for the failures."""
    semaphore = asyncio.Semaphore(jobs)
    failures: dict[str, str] = {}

    async def one(hash_value: str) -> None:
        async with semaphore:
            error = await fetch_object(hash_value, object_dir / hash_value)
        if error:
            failures[hash_value] = error

    await asyncio.gather(*(one(h) for h in hashes))
    return failures


async def prefetch(hashes: list[str], object_dir: Path, jobs: int, rounds: int) -> dict:
    pending = hashes
    failures: dict[str, str] = {}
    for attempt in range(1, rounds + 1):
        failures = await fetch_all(pending, object_dir, jobs)
        print(
            f"round {attempt}/{rounds}: "
            f"{len(pending) - len(failures)}/{len(pending)} fetched or verified"
        )
        if not failures:
            break
        pending = list(failures)
        if attempt < rounds:
            await asyncio.sleep(20 * attempt)
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--repo-root", type=Path, default=Path.cwd(), help="Repository to scan."
    )
    parser.add_argument(
        "--store",
        type=Path,
        default=os.environ.get("ExternalData_OBJECT_STORES") or None,
        help="ExternalData object store (default: $ExternalData_OBJECT_STORES).",
    )
    parser.add_argument("--jobs", type=int, default=16, help="Concurrent downloads.")
    parser.add_argument(
        "--rounds", type=int, default=3, help="Attempts for failing objects."
    )
    args = parser.parse_args()
    if args.store is None:
        parser.error("--store or ExternalData_OBJECT_STORES is required")

    repo_root = args.repo_root.resolve()
    hashes = collect_hashes(repo_root)
    print(f"{len(hashes)} unique objects in {sum(map(len, hashes.values()))} links")

    object_dir = Path(args.store) / "SHA512"
    object_dir.mkdir(parents=True, exist_ok=True)

    start = time.monotonic()
    failures = asyncio.run(prefetch(list(hashes), object_dir, args.jobs, args.rounds))
    print(f"finished in {time.monotonic() - start:.0f}s")

    if failures:
        print(
            f"error: {len(failures)} object(s) could not be fetched:", file=sys.stderr
        )
        for hash_value, error in sorted(failures.items()):
            links = ", ".join(str(p.relative_to(repo_root)) for p in hashes[hash_value])
            print(f"  {links}\n    {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
