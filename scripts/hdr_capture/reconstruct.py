#!/usr/bin/env python3
"""Reconstruct per-view HDR mirror-ball environments from DNG captures."""

from __future__ import annotations

import argparse
import json
import tempfile
import zipfile
from pathlib import Path

import cv2
import numpy as np

from equirectangular import fill_preview, mirror_ball_to_equirectangular, save_hdr
from inspect_metadata import inspect_file, write_report
from raw_pipeline import decode_linear, merge_stack, preview_linear, read_exposures, write_hdr
from sphere_geometry import load_circle, mirror_ball_directions, save_circle_debug


def input_root(input_path: Path, temp_dir: Path | None):
    if input_path.is_file() and input_path.suffix.lower() == ".zip":
        temp_dir.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(input_path) as archive:
            archive.extractall(temp_dir)
        return temp_dir
    return input_path


def inspect_capture(root: Path, output: Path):
    rows = [inspect_file(path) for path in sorted(root.glob("view_*/*.dng"))]
    if not rows:
        raise SystemExit(f"no DNG files found under {root}")
    report = output / "exposure_report.csv"
    write_report(rows, report)
    return report


def process_view(root: Path, output: Path, report: Path, view: str, annotation: Path,
                 align: bool, width: int, height: int):
    exposures = read_exposures(root / view, report)
    hdr, stack_coverage, alignments = merge_stack(exposures, align=align)
    view_output = output / view
    view_output.mkdir(parents=True, exist_ok=True)
    write_hdr(view_output / "merged_mirror_ball.hdr", hdr)
    cv2.imwrite(str(view_output / "merged_preview.png"), cv2.cvtColor(preview_linear(hdr), cv2.COLOR_RGB2BGR))
    cv2.imwrite(str(view_output / "stack_coverage.png"), np.rint(stack_coverage * 255).astype(np.uint8))

    circle = load_circle(annotation)
    reference, _ = decode_linear(exposures[len(exposures) // 2].path)
    save_circle_debug(preview_linear(reference), circle, view_output / "sphere_circle.png")
    directions, sphere_valid = mirror_ball_directions(hdr.shape[:2], circle)
    environment, coverage = mirror_ball_to_equirectangular(hdr, directions, sphere_valid, width, height)
    save_hdr(view_output / "environment.hdr", environment)
    cv2.imwrite(str(view_output / "environment_preview.png"), cv2.cvtColor(fill_preview(environment), cv2.COLOR_RGB2BGR))
    cv2.imwrite(str(view_output / "coverage.png"), np.rint(coverage * 255).astype(np.uint8))
    (view_output / "alignment.txt").write_text("\n".join(
        f"{exposure.path.name}: {shift}" for exposure, shift in zip(exposures, alignments)
    ) + "\n")
    return {"view": view, "circle": circle, "coverage_fraction": float(np.mean(coverage > 0.05))}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--annotations", type=Path, default=Path("tests/assets/hdr_capture/annotations"))
    parser.add_argument("--view", choices=("view_A", "view_B", "both"), default="view_A")
    parser.add_argument("--no-align", action="store_true")
    parser.add_argument("--width", type=int, default=1024)
    parser.add_argument("--height", type=int, default=512)
    options = parser.parse_args()
    options.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="hiddenworld_hdr_input-") as temp:
        root = input_root(options.input, Path(temp))
        report = inspect_capture(root, options.output)
        views = ("view_A", "view_B") if options.view == "both" else (options.view,)
        results = []
        for view in views:
            annotation = options.annotations / f"{view}.json"
            if not annotation.exists():
                raise SystemExit(f"missing manual circle annotation: {annotation}")
            results.append(process_view(root, options.output, report, view, annotation,
                                        not options.no_align, options.width, options.height))
        (options.output / "reconstruction_report.json").write_text(json.dumps(results, indent=2) + "\n")


if __name__ == "__main__":
    main()
