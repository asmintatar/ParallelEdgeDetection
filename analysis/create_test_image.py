#!/usr/bin/env python3
"""Create a deterministic synthetic 3840x2160 BGR test image."""

import argparse
from pathlib import Path

import cv2
import numpy as np


def create_test_image(path: Path) -> None:
    width, height = 3840, 2160
    image = np.zeros((height, width, 3), dtype=np.uint8)
    image[:, :, 0] = np.broadcast_to(
        np.arange(width, dtype=np.uint16) % 256, (height, width)
    )
    image[:, :, 1] = np.broadcast_to(
        np.arange(height, dtype=np.uint16)[:, None] % 256, (height, width)
    )
    image[540:1620, 960:2880] = (255, 255, 255)
    cv2.rectangle(image, (320, 240), (3520, 1920), (0, 0, 255), 8)

    path.parent.mkdir(parents=True, exist_ok=True)
    if not cv2.imwrite(str(path), image):
        raise OSError(f"Could not write test image: {path}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("outputs/serial_test_4k.png"),
        help="destination PNG (default: outputs/serial_test_4k.png)",
    )
    args = parser.parse_args()
    create_test_image(args.output)
    print(f"Created deterministic synthetic 3840x2160 image: {args.output}")


if __name__ == "__main__":
    main()
