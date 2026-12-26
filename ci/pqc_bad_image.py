#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0
"""
Make a copy of the signed pqc_boot_verify app that the bootloader must reject.

  signature  corrupt the magic byte of the PQC signature block
  overlap    move a segment into the RAM that PQC verification uses
"""
import argparse
import os
import re
import struct

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LAYOUT_H = os.path.join(
    REPO_ROOT, "examples", "pqc_boot_verify", "bootloader_components",
    "esp_image_verify", "include", "pqc_mem_layout.h"
)

PQC_BLOCK_SIZE = 8192
PQC_MAGIC = 0xE8
IMAGE_HEADER_SIZE = 24
SEGMENT_HEADER = "<II"  # load address, length
SRAM_SEARCH_SIZE = 512 * 1024
# Below the end of app SRAM, inside the default 56 KB PQC region.
OVERLAP_OFFSET = 32 * 1024


def sram_boundary(chip: str) -> int:
    with open(LAYOUT_H, encoding="utf-8") as f:
        text = f.read()
    pattern = (rf"CONFIG_IDF_TARGET_{chip.upper()}\)\s*"
               r"#define PQC_SRAM_BOUNDARY (0x[0-9a-fA-F]+)")
    match = re.search(pattern, text)
    if match is None:
        raise SystemExit(f"no PQC_SRAM_BOUNDARY for {chip} in {LAYOUT_H}")
    return int(match.group(1), 16)


def break_signature(image: bytearray) -> None:
    block = len(image) - PQC_BLOCK_SIZE
    if image[block] != PQC_MAGIC:
        raise SystemExit("the image does not end with a PQC signature block")
    image[block] ^= 0xFF


def move_segment(image: bytearray, boundary: int) -> None:
    segments = []
    offset = IMAGE_HEADER_SIZE
    for _ in range(image[1]):
        addr, length = struct.unpack_from(SEGMENT_HEADER, image, offset)
        if boundary - SRAM_SEARCH_SIZE <= addr < boundary:
            segments.append((length, offset))
        offset += struct.calcsize(SEGMENT_HEADER) + length
    if not segments:
        raise SystemExit("the image has no SRAM segment")
    _, offset = min(segments)
    struct.pack_into("<I", image, offset, boundary - OVERLAP_OFFSET)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("kind", choices=["signature", "overlap"])
    ap.add_argument("app", help="signed application binary")
    ap.add_argument("output")
    ap.add_argument("--chip", required=True)
    args = ap.parse_args()

    with open(args.app, "rb") as f:
        image = bytearray(f.read())
    if args.kind == "signature":
        break_signature(image)
    else:
        move_segment(image, sram_boundary(args.chip))
    with open(args.output, "wb") as f:
        f.write(image)


if __name__ == "__main__":
    main()
