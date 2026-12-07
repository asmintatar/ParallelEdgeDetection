#!/usr/bin/env python3
"""Create performance plots from measured serial, OpenMP, and MPI CSV files."""

import argparse
import csv
import math
import sys
from collections import defaultdict
from pathlib import Path
from typing import Dict, Iterable, List, Mapping, Optional, Sequence, Tuple


REQUIRED_COLUMNS = {
    "implementation",
    "workers",
    "schedule",
    "repetition",
    "input",
    "width",
    "height",
    "grayscale_ms",
    "sobel_ms",
    "threshold_ms",
    "total_ms",
    "white_pixels",
}
MEASUREMENT_FILES = {
    "serial": "serial_timings.csv",
    "openmp": "openmp_timings.csv",
    "mpi": "mpi_timings.csv",
}
STAGES = ("grayscale_ms", "sobel_ms", "threshold_ms")
IMPLEMENTATIONS = ("serial", "openmp", "mpi")


def load_measurements(path: Path, expected_implementation: str) -> List[dict]:
    if not path.is_file():
        raise FileNotFoundError(f"Missing measurement file: {path}")

    rows = []
    repetitions_by_experiment = defaultdict(set)
    with path.open("r", newline="", encoding="utf-8-sig") as source:
        reader = csv.DictReader(source)
        columns = set(reader.fieldnames or ())
        missing_columns = sorted(REQUIRED_COLUMNS - columns)
        if missing_columns:
            raise ValueError(
                f"{path} is missing required CSV columns: "
                + ", ".join(missing_columns)
            )
        for line_number, row in enumerate(reader, start=2):
            implementation = (row.get("implementation") or "").strip().lower()
            if implementation != expected_implementation:
                raise ValueError(
                    f"{path}:{line_number}: expected implementation "
                    f"{expected_implementation!r}, found {implementation!r}"
                )
            try:
                workers = int(row["workers"])
                repetition = int(row["repetition"])
                width = int(row["width"])
                height = int(row["height"])
                white_pixels = int(row["white_pixels"])
                durations = {
                    column: float(row[column])
                    for column in (*STAGES, "total_ms")
                }
            except (TypeError, ValueError) as error:
                raise ValueError(
                    f"{path}:{line_number}: worker count, repetition, and "
                    "durations must be numeric"
                ) from error
            if workers <= 0 or repetition <= 0 or width <= 0 or height <= 0:
                raise ValueError(
                    f"{path}:{line_number}: workers, repetition, and image "
                    "dimensions must be positive"
                )
            if white_pixels < 0 or white_pixels > width * height:
                raise ValueError(
                    f"{path}:{line_number}: white pixel count is outside the "
                    "image dimensions"
                )
            for column, duration in durations.items():
                if not math.isfinite(duration) or duration < 0:
                    raise ValueError(
                        f"{path}:{line_number}: {column} must be finite and non-negative"
                    )
            schedule = (row.get("schedule") or "").strip()
            if not schedule:
                raise ValueError(f"{path}:{line_number}: schedule must not be empty")
            input_path = (row.get("input") or "").strip()
            if not input_path:
                raise ValueError(f"{path}:{line_number}: input path must not be empty")
            experiment = (workers, schedule)
            if repetition in repetitions_by_experiment[experiment]:
                raise ValueError(
                    f"{path}:{line_number}: duplicate repetition {repetition} "
                    f"for workers={workers}, schedule={schedule!r}"
                )
            repetitions_by_experiment[experiment].add(repetition)
            rows.append(
                {
                    "implementation": implementation,
                    "workers": workers,
                    "schedule": schedule,
                    "repetition": repetition,
                    "input": input_path,
                    "width": width,
                    "height": height,
                    "white_pixels": white_pixels,
                    **durations,
                }
            )
    if not rows:
        raise ValueError(f"Measurement file contains no data rows: {path}")
    incomplete = [
        f"workers={workers}, schedule={schedule!r}: {len(repetitions)}"
        for (workers, schedule), repetitions in repetitions_by_experiment.items()
        if len(repetitions) < 5
    ]
    if incomplete:
        raise ValueError(
            f"{path} has experiments with fewer than five repetitions: "
            + "; ".join(incomplete)
        )
    return rows


def mean_by_group(
    rows: Iterable[Mapping[str, object]], group_columns: Sequence[str], value_column: str
) -> Dict[Tuple[object, ...], float]:
    groups = defaultdict(list)
    for row in rows:
        key = tuple(row[column] for column in group_columns)
        groups[key].append(float(row[value_column]))
    return {key: sum(values) / len(values) for key, values in groups.items()}


def scaling_values(
    rows: Sequence[Mapping[str, object]],
    baseline_workers: int = 1,
    value_column: str = "total_ms",
) -> Dict[Tuple[str, int], Tuple[float, float]]:
    """Return each (schedule, workers) group's duration and same-schedule speedup."""
    means = mean_by_group(rows, ("schedule", "workers"), value_column)
    values = {}
    for (schedule, workers), duration in means.items():
        baseline = means.get((schedule, baseline_workers))
        if baseline is not None and baseline > 0 and duration > 0:
            values[(str(schedule), int(workers))] = (
                duration,
                baseline / duration,
            )
    return values


def _import_matplotlib():
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as pyplot
    except ImportError as error:
        raise RuntimeError(
            "Matplotlib is required to create plots; install it in the active "
            "Python environment and try again."
        ) from error
    return pyplot


def _save_figure(figure, path: Path) -> None:
    figure.tight_layout()
    figure.savefig(path, dpi=160)
    figure.clear()
    print(f"Created: {path}")


def _plot_total_comparison(data: Mapping[str, Sequence[dict]], output_dir: Path) -> None:
    pyplot = _import_matplotlib()
    figure, axis = pyplot.subplots()
    for implementation in ("serial", "mpi"):
        means = mean_by_group(data[implementation], ("workers",), "total_ms")
        workers = sorted(int(key[0]) for key in means)
        axis.plot(
            workers,
            [means[(workers,)] for workers in workers],
            marker="o",
            label=implementation.upper(),
        )
    openmp_means = mean_by_group(
        data["openmp"], ("schedule", "workers"), "total_ms"
    )
    for schedule in sorted({str(key[0]) for key in openmp_means}):
        keys = sorted(
            (key for key in openmp_means if key[0] == schedule),
            key=lambda key: int(key[1]),
        )
        axis.plot(
            [int(key[1]) for key in keys],
            [openmp_means[key] for key in keys],
            marker="o",
            label=f"OPENMP ({schedule})",
        )
    axis.set_title("Mean total pipeline time")
    axis.set_xlabel("Workers (threads for OpenMP, processes for MPI)")
    axis.set_ylabel("Time (ms)")
    axis.grid(True, alpha=0.3)
    axis.legend(title="Implementation")
    _save_figure(figure, output_dir / "total_time_comparison.png")


def _plot_scaling(
    rows: Sequence[dict],
    serial_rows: Optional[Sequence[dict]],
    implementation: str,
    output_dir: Path,
) -> None:
    pyplot = _import_matplotlib()
    means = mean_by_group(rows, ("schedule", "workers"), "total_ms")
    serial_baseline = None
    if serial_rows is not None:
        serial_means = mean_by_group(serial_rows, ("workers",), "total_ms")
        serial_baseline = serial_means.get((1,))
    schedules = sorted({str(key[0]) for key in means})
    figure, axis = pyplot.subplots()
    for schedule in schedules:
        keys = sorted(
            (key for key in means if key[0] == schedule),
            key=lambda key: int(key[1]),
        )
        workers = [int(key[1]) for key in keys]
        durations = [means[key] for key in keys]
        own_baseline = means.get((schedule, 1))
        if own_baseline is None:
            print(
                f"{implementation.upper()} schedule {schedule!r}: "
                "no 1-worker measurement; own-baseline speedup omitted."
            )
        else:
            axis.plot(
                workers,
                [own_baseline / duration if duration > 0 else float("nan")
                 for duration in durations],
                marker="o",
                label=f"{schedule}: own 1-worker baseline",
            )
        if serial_baseline is not None:
            axis.plot(
                workers,
                [serial_baseline / duration if duration > 0 else float("nan")
                 for duration in durations],
                marker="x",
                linestyle="--",
                label=f"{schedule}: serial baseline",
            )
    axis.set_title(f"{implementation.upper()} speedup")
    axis.set_xlabel("Workers (threads for OpenMP, processes for MPI)")
    axis.set_ylabel("Speedup (baseline time / parallel time)")
    axis.grid(True, alpha=0.3)
    axis.legend()
    _save_figure(figure, output_dir / f"{implementation}_speedup.png")


def _plot_efficiency(
    rows: Sequence[dict], implementation: str, output_dir: Path
) -> None:
    pyplot = _import_matplotlib()
    values = scaling_values(rows)
    schedules = sorted({schedule for schedule, _ in values})
    figure, axis = pyplot.subplots()
    for schedule in schedules:
        points = sorted(
            (workers, speedup)
            for (candidate_schedule, workers), (_, speedup) in values.items()
            if candidate_schedule == schedule
        )
        axis.plot(
            [workers for workers, _ in points],
            [speedup / workers * 100.0 for workers, speedup in points],
            marker="o",
            label=schedule,
        )
    axis.set_title(f"{implementation.upper()} efficiency")
    axis.set_xlabel("Workers (threads for OpenMP, processes for MPI)")
    axis.set_ylabel("Efficiency (%) = speedup / workers x 100")
    axis.grid(True, alpha=0.3)
    axis.legend(title="Schedule")
    _save_figure(figure, output_dir / f"{implementation}_efficiency.png")


def _plot_pipeline_stages(
    data: Mapping[str, Sequence[dict]], output_dir: Path
) -> None:
    pyplot = _import_matplotlib()
    figure, axis = pyplot.subplots()
    labels = {"grayscale_ms": "Grayscale", "sobel_ms": "Sobel", "threshold_ms": "Threshold"}
    for implementation in IMPLEMENTATIONS:
        for stage in STAGES:
            stage_means = mean_by_group(data[implementation], ("workers",), stage)
            worker_counts = sorted(int(key[0]) for key in stage_means)
            axis.plot(
                worker_counts,
                [stage_means[(workers,)] for workers in worker_counts],
                marker="o",
                label=f"{implementation.upper()} {labels[stage]}",
            )
    axis.set_title("Mean pipeline stage times")
    axis.set_xlabel("Workers (threads for OpenMP, processes for MPI)")
    axis.set_ylabel("Time (ms)")
    axis.grid(True, alpha=0.3)
    axis.legend()
    _save_figure(figure, output_dir / "pipeline_stages.png")


def _plot_openmp_schedules(rows: Sequence[dict], output_dir: Path) -> None:
    pyplot = _import_matplotlib()
    means = mean_by_group(rows, ("schedule", "workers"), "total_ms")
    schedules = sorted({str(key[0]) for key in means})
    figure, axis = pyplot.subplots()
    for schedule in schedules:
        keys = sorted(
            (key for key in means if key[0] == schedule),
            key=lambda key: int(key[1]),
        )
        axis.plot(
            [int(key[1]) for key in keys],
            [means[key] for key in keys],
            marker="o",
            label=schedule,
        )
    axis.set_title("OpenMP schedule comparison")
    axis.set_xlabel("Thread count")
    axis.set_ylabel("Mean total pipeline time (ms)")
    axis.grid(True, alpha=0.3)
    axis.legend(title="Schedule")
    _save_figure(figure, output_dir / "openmp_schedules.png")


def generate_plots(data_dir: Path, output_dir: Path) -> List[str]:
    measurements = {}
    missing = []
    for implementation, filename in MEASUREMENT_FILES.items():
        path = data_dir / filename
        try:
            measurements[implementation] = load_measurements(path, implementation)
        except FileNotFoundError as error:
            missing.append(implementation)
            print(str(error), file=sys.stderr)

    available_rows = [
        row
        for rows in measurements.values()
        for row in rows
    ]
    if available_rows:
        image_paths = {
            Path(row["input"]).resolve() for row in available_rows
        }
        dimensions = {
            (row["width"], row["height"]) for row in available_rows
        }
        if len(image_paths) > 1 or len(dimensions) > 1:
            raise ValueError(
                "Measurement CSVs must use the same input image and dimensions; "
                f"found inputs={sorted(str(path) for path in image_paths)} and "
                f"dimensions={sorted(dimensions)}"
            )

    output_dir.mkdir(parents=True, exist_ok=True)
    if all(name in measurements for name in IMPLEMENTATIONS):
        _plot_total_comparison(measurements, output_dir)
        _plot_pipeline_stages(measurements, output_dir)
    else:
        missing_names = ", ".join(
            MEASUREMENT_FILES[name]
            for name in IMPLEMENTATIONS
            if name not in measurements
        )
        print(
            "Skipped serial/OpenMP/MPI comparison and combined pipeline-stage "
            f"plots; missing real measurements: {missing_names}.",
            file=sys.stderr,
        )

    serial_rows = measurements.get("serial")
    for implementation in ("openmp", "mpi"):
        rows = measurements.get(implementation)
        if rows is None:
            continue
        _plot_scaling(rows, serial_rows, implementation, output_dir)
        _plot_efficiency(rows, implementation, output_dir)
    if "openmp" in measurements:
        _plot_openmp_schedules(measurements["openmp"], output_dir)

    if missing:
        print(
            "Some figures were skipped because actual measurement files are "
            "not available. No values were inferred or generated.",
            file=sys.stderr,
        )
    return missing


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--data-dir",
        type=Path,
        default=Path("outputs"),
        help="directory containing the three *_timings.csv files",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=Path("outputs/plots"),
        help="directory for generated PNG charts",
    )
    args = parser.parse_args(argv)
    try:
        missing = generate_plots(args.data_dir, args.output_dir)
    except (OSError, RuntimeError, ValueError) as error:
        print(f"Plot generation error: {error}", file=sys.stderr)
        return 2
    return 1 if missing else 0


if __name__ == "__main__":
    raise SystemExit(main())
