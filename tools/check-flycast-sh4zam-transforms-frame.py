"""Check the static two-path SH4ZAM PVR lesson frame.

This checker validates composition only. It does not measure performance or
prove physical-Dreamcast behavior; those remain separate milestones.
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

WIDTH, HEIGHT = 640, 480


def dimensions(path: Path) -> tuple[int, int]:
    if shutil.which("magick"):
        command = ["magick", "identify"]
    elif shutil.which("identify"):
        command = ["identify"]
    else:
        raise RuntimeError("ImageMagick identify is required")
    result = subprocess.run(command + ["-format", "%w %h", str(path)],
                            check=True, capture_output=True, text=True,
                            timeout=30)
    width, height = map(int, result.stdout.split())
    if width < 320 or height < 240 or not 1.30 <= width / height <= 1.36:
        raise ValueError(f"unexpected capture dimensions: {width}x{height}")
    return width, height


def read_rgb(path: Path) -> tuple[int, int, bytes]:
    if shutil.which("magick"):
        command = ["magick"]
    elif shutil.which("convert"):
        command = ["convert"]
    else:
        raise RuntimeError("ImageMagick convert or magick is required")
    width, height = dimensions(path)
    result = subprocess.run(
        command + [str(path), "-resize", "640x480!", "-alpha", "off",
                   "-colorspace", "sRGB", "-depth", "8", "RGB:-"],
        check=True, capture_output=True, timeout=30)
    expected = WIDTH * HEIGHT * 3
    if len(result.stdout) != expected:
        raise ValueError(f"expected {expected} RGB bytes, got {len(result.stdout)}")
    return width, height, result.stdout


def count(data: bytes, region: tuple[int, int, int, int], predicate) -> int:
    left, top, right, bottom = region
    total = 0
    for y in range(top, bottom):
        for x in range(left, right):
            offset = (y * WIDTH + x) * 3
            if predicate(data[offset], data[offset + 1], data[offset + 2]):
                total += 1
    return total


def check_frame(data: bytes) -> tuple[bool, list[str]]:
    left = count(data, (45, 165, 315, 430),
                 lambda r, g, b: r > 100 and r > g * 1.12 and r > b * 1.25)
    right = count(data, (325, 165, 595, 430),
                  lambda r, g, b: b > 85 and b > r * 1.18 and g > r * 1.12)
    title = count(data, (20, 8, 620, 145),
                  lambda r, g, b: r > 0.72 * 255 and g > 0.72 * 255 and b > 0.72 * 255)
    background = count(data, (0, 0, WIDTH, HEIGHT),
                       lambda r, g, b: r < 35 and g < 45 and b < 70)
    measurements = [
        f"baseline warm pixels: {left}",
        f"SH4ZAM cyan pixels: {right}",
        f"lesson label pixels: {title}",
        f"dark composition pixels: {background}",
    ]
    failures = []
    if left < 250:
        failures.append(f"baseline region needs >=250 warm pixels, got {left}")
    if right < 250:
        failures.append(f"SH4ZAM region needs >=250 cyan pixels, got {right}")
    if title < 50:
        failures.append(f"lesson label needs >=50 bright pixels, got {title}")
    if background < 30_000:
        failures.append(f"dark composition needs >=30000 pixels, got {background}")
    return not failures, measurements + ["FAIL: " + item for item in failures]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("capture", type=Path)
    args = parser.parse_args(argv)
    if not args.capture.is_file():
        print(f"Image not found: {args.capture}", file=sys.stderr)
        return 2
    try:
        _, _, data = read_rgb(args.capture)
        passed, output = check_frame(data)
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
        print(f"SH4ZAM transform frame check failed: {error}", file=sys.stderr)
        return 2
    for item in output:
        print(item)
    if passed:
        print("PASS: Flycast rendered both equivalent transform paths and the lesson label.")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
