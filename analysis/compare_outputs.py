#!/usr/bin/env python3
"""Compare serial and parallel output PNGs pixel by pixel."""

import argparse
import sys
from pathlib import Path
from typing import Iterable, Optional, Sequence, Tuple

import cv2
import numpy as np


def parse_row_counts(value: str) -> Tuple[int, ...]:
    try:
        counts = tuple(int(part.strip()) for part in value.split(","))
    except ValueError as error:
        raise argparse.ArgumentTypeError(
            "MPI row counts must be comma-separated positive integers"
        ) from error
    if not counts or any(count <= 0 for count in counts):
        raise argparse.ArgumentTypeError(
            "MPI row counts must be comma-separated positive integers"
        )
    return counts


def read_output(path: Path) -> np.ndarray:
    if not path.is_file():
        raise FileNotFoundError(f"Image does not exist: {path}")
    image = cv2.imread(str(path), cv2.IMREAD_UNCHANGED)
    if image is None:
        raise ValueError(f"Image is unreadable: {path}")
    if image.dtype != np.uint8 or image.ndim != 2:
        raise ValueError(
            f"Expected an 8-bit single-channel output image at {path}; "
            f"found dtype={image.dtype}, shape={image.shape}"
        )
    return image


def validate_row_counts(row_counts: Iterable[int], image_rows: int) -> Tuple[int, ...]:
    counts = tuple(row_counts)
    if any(count <= 0 for count in counts):
        raise ValueError("MPI row counts must all be positive.")
    if sum(counts) != image_rows:
        raise ValueError(
            f"MPI row counts sum to {sum(counts)}, but the image has "
            f"{image_rows} rows."
        )
    return counts


def boundary_mismatch_count(
    mismatch_mask: np.ndarray, row_counts: Sequence[int]
) -> Tuple[Tuple[int, int], ...]:
    counts = validate_row_counts(row_counts, mismatch_mask.shape[0])
    boundaries = []
    boundary_row = 0
    for count in counts[:-1]:
        boundary_row += count
        rows = (boundary_row - 1, boundary_row)
        count_near_boundary = int(np.count_nonzero(mismatch_mask[list(rows), :]))
        boundaries.append((boundary_row, count_near_boundary))
    return tuple(boundaries)


def compare_arrays(
    expected: np.ndarray,
    actual: np.ndarray,
    label: str,
    max_locations: int = 50,
    row_counts: Optional[Sequence[int]] = None,
) -> bool:
    expected_white = int(np.count_nonzero(expected == 255))
    actual_white = int(np.count_nonzero(actual == 255))
    white_pixels_match = expected_white == actual_white
    print(
        f"{label}: white pixel count - serial={expected_white}, "
        f"candidate={actual_white} "
        f"({'match' if white_pixels_match else 'DIFFERENT'})"
    )
    if expected.shape != actual.shape:
        print(
            f"{label}: DIMENSION MISMATCH: expected {expected.shape}, "
            f"found {actual.shape}"
        )
        return False

    if row_counts is not None:
        validate_row_counts(row_counts, expected.shape[0])
    mismatch_mask = expected != actual
    locations = np.argwhere(mismatch_mask)
    count = int(locations.shape[0])
    if count == 0:
        print(
            f"{label}: PASS - dimensions and all pixels match "
            f"({expected.shape[1]}x{expected.shape[0]})."
        )
        if row_counts is not None:
            print(f"{label}: MPI row partition is valid: {tuple(row_counts)}")
        return True

    print(f"{label}: FAIL - {count} differing pixel(s) of {expected.size}.")
    shown = locations[:max_locations]
    for row, column in shown:
        print(
            f"  (row={int(row)}, column={int(column)}): "
            f"serial={int(expected[row, column])}, "
            f"candidate={int(actual[row, column])}"
        )
    if count > len(shown):
        print(f"  ... {count - len(shown)} additional locations omitted.")
    if row_counts is not None:
        try:
            for row, boundary_count in boundary_mismatch_count(
                mismatch_mask, row_counts
            ):
                print(
                    f"  MPI partition boundary before row {row}: "
                    f"{boundary_count} differing pixel(s) in adjacent rows"
                )
        except ValueError as error:
            print(f"{label}: invalid MPI row partition: {error}")
            return False
    return False


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Compare parallel PNG output against the serial reference. "
            "Unspecified parallel implementations are reported as not tested."
        )
    )
    parser.add_argument("--serial", required=True, type=Path, help="serial reference PNG")
    parser.add_argument("--openmp", type=Path, help="OpenMP output PNG")
    parser.add_argument("--mpi", type=Path, help="MPI output PNG")
    parser.add_argument(
        "--mpi-row-counts",
        type=parse_row_counts,
        help="MPI rows per rank, e.g. 720,720,720 (must sum to image height)",
    )
    parser.add_argument(
        "--max-locations",
        type=int,
        default=50,
        help="maximum differing pixel coordinates to print (default: 50)",
    )
    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.max_locations < 0:
        parser.error("--max-locations must be zero or greater")
    if args.mpi_row_counts is not None and args.mpi is None:
        parser.error("--mpi-row-counts requires --mpi")

    try:
        reference = read_output(args.serial)
        print(f"Serial reference: {args.serial} ({reference.shape[1]}x{reference.shape[0]})")
        passed = True
        compared = 0
        for label, candidate_path in (("OpenMP", args.openmp), ("MPI", args.mpi)):
            if candidate_path is None:
                print(f"{label}: NOT TESTED - no output path supplied.")
                continue
            row_counts = args.mpi_row_counts if label == "MPI" else None
            candidate = read_output(candidate_path)
            print(f"Comparing {label}: {candidate_path}")
            passed = compare_arrays(
                reference, candidate, label, args.max_locations, row_counts
            ) and passed
            compared += 1
        if compared == 0:
            print("No parallel outputs were supplied; no parallel validation was performed.")
            return 2
        return 0 if passed else 1
    except (OSError, ValueError, cv2.error) as error:
        print(f"Comparison error: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
