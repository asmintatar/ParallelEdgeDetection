"""Focused tests for CSV scaling and image comparison helpers."""

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

import cv2
import numpy as np

from compare_outputs import (
    boundary_mismatch_count,
    compare_arrays,
    main as compare_main,
    validate_row_counts,
)
from plot_results import generate_plots, load_measurements, scaling_values


class CompareOutputsTests(unittest.TestCase):
    def test_exact_pixel_comparison_and_mismatch_locations(self):
        expected = np.array([[0, 255], [10, 100]], dtype=np.uint8)
        self.assertTrue(compare_arrays(expected, expected.copy(), "fixture"))
        actual = expected.copy()
        actual[1, 0] = 11
        self.assertFalse(compare_arrays(expected, actual, "fixture"))

    def test_mpi_partition_boundaries_and_uneven_partition(self):
        mismatch = np.zeros((5, 3), dtype=bool)
        mismatch[1, 2] = True
        mismatch[2, 0] = True
        self.assertEqual(validate_row_counts((2, 3), 5), (2, 3))
        self.assertEqual(boundary_mismatch_count(mismatch, (2, 3)), ((2, 2),))
        with self.assertRaises(ValueError):
            validate_row_counts((2, 2), 5)

    def test_comparison_cli_checks_output_files_and_uneven_mpi_chunks(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            serial_path = root / "serial.png"
            mpi_path = root / "mpi.png"
            serial = np.zeros((5, 3), dtype=np.uint8)
            serial[2, 1] = 255
            self.assertTrue(cv2.imwrite(str(serial_path), serial))
            self.assertTrue(cv2.imwrite(str(mpi_path), serial.copy()))

            arguments = [
                "--serial",
                str(serial_path),
                "--mpi",
                str(mpi_path),
                "--mpi-row-counts",
                "2,3",
            ]
            self.assertEqual(compare_main(arguments), 0)
            changed = serial.copy()
            changed[1, 0] = 255
            self.assertTrue(cv2.imwrite(str(mpi_path), changed))
            self.assertEqual(compare_main(arguments), 1)


class PlotResultsTests(unittest.TestCase):
    def test_speedup_uses_each_schedule_own_single_worker_baseline(self):
        rows = [
            {"schedule": "static", "workers": 1, "total_ms": 100.0},
            {"schedule": "static", "workers": 2, "total_ms": 40.0},
            {"schedule": "dynamic", "workers": 1, "total_ms": 120.0},
            {"schedule": "dynamic", "workers": 2, "total_ms": 60.0},
        ]
        values = scaling_values(rows)
        self.assertEqual(values[("static", 2)], (40.0, 2.5))
        self.assertEqual(values[("dynamic", 2)], (60.0, 2.0))

    def test_csv_requires_expected_schema_and_measured_rows(self):
        with TemporaryDirectory() as directory:
            csv_path = Path(directory) / "serial_timings.csv"
            csv_path.write_text(
                "implementation,workers,schedule,repetition,input,width,height,"
                "grayscale_ms,sobel_ms,threshold_ms,total_ms,white_pixels\n"
                + "".join(
                    f"serial,1,serial,{repetition},fixture.png,4,3,"
                    f"1.0,2.0,3.0,6.0,0\n"
                    for repetition in range(1, 6)
                ),
                encoding="utf-8",
            )
            rows = load_measurements(csv_path, "serial")
            self.assertEqual(rows[0]["total_ms"], 6.0)
            with self.assertRaises(ValueError):
                load_measurements(csv_path, "openmp")
            csv_path.write_text(
                "implementation,workers,schedule,repetition,input,width,height,"
                "grayscale_ms,sobel_ms,threshold_ms,total_ms,white_pixels\n"
                "serial,1,serial,1,fixture.png,4,3,1.0,2.0,3.0,6.0,0\n",
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ValueError, "fewer than five repetitions"):
                load_measurements(csv_path, "serial")

    def test_plots_use_supplied_measurement_rows_and_report_missing_inputs(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            data_dir = root / "data"
            output_dir = root / "plots"
            data_dir.mkdir()
            header = (
                "implementation,workers,schedule,repetition,input,width,height,"
                "grayscale_ms,sobel_ms,threshold_ms,total_ms,white_pixels\n"
            )
            samples = {
                "serial": tuple(
                    f"serial,1,serial,{repetition},fixture.png,3840,2160,"
                    "10,20,5,35,100\n"
                    for repetition in range(1, 6)
                ),
                "openmp": (
                    *(
                        f"openmp,1,static,{repetition},fixture.png,3840,2160,"
                        "10,20,5,35,100\n"
                        for repetition in range(1, 6)
                    ),
                    *(
                        f"openmp,2,static,{repetition},fixture.png,3840,2160,"
                        "5,10,3,18,100\n"
                        for repetition in range(1, 6)
                    ),
                ),
                "mpi": (
                    *(
                        f"mpi,1,mpi,{repetition},fixture.png,3840,2160,"
                        "11,21,5,37,100\n"
                        for repetition in range(1, 6)
                    ),
                    *(
                        f"mpi,2,mpi,{repetition},fixture.png,3840,2160,"
                        "6,11,3,20,100\n"
                        for repetition in range(1, 6)
                    ),
                ),
            }
            for implementation, lines in samples.items():
                filename = f"{implementation}_timings.csv"
                (data_dir / filename).write_text(
                    header + "".join(lines), encoding="utf-8"
                )

            self.assertEqual(generate_plots(data_dir, output_dir), [])
            expected_plots = {
                "total_time_comparison.png",
                "openmp_speedup.png",
                "mpi_speedup.png",
                "openmp_efficiency.png",
                "mpi_efficiency.png",
                "pipeline_stages.png",
                "openmp_schedules.png",
            }
            self.assertEqual(
                {path.name for path in output_dir.glob("*.png")}, expected_plots
            )

            (data_dir / "mpi_timings.csv").unlink()
            missing = generate_plots(data_dir, root / "partial_plots")
            self.assertEqual(missing, ["mpi"])
            self.assertFalse((root / "partial_plots" / "total_time_comparison.png").exists())


if __name__ == "__main__":
    unittest.main()
