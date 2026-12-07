#!/usr/bin/env python3
"""Inspect DNG metadata and raw-sensor statistics for a capture archive."""

import argparse
import csv
from fractions import Fraction
from pathlib import Path

import exifread
import numpy as np
import rawpy


def tag_value(tags, *names):
    for name in names:
        if name in tags:
            return str(tags[name])
    return ""


def numeric_tag(tags, *names):
    for name in names:
        tag = tags.get(name)
        if tag is None:
            continue
        try:
            value = tag.values[0] if hasattr(tag, "values") and len(tag.values) == 1 else tag.values
            return float(value)
        except (TypeError, ValueError, ZeroDivisionError):
            try:
                return float(Fraction(str(tag)))
            except (TypeError, ValueError, ZeroDivisionError):
                return ""
    return ""


def raw_pattern(raw):
    pattern = raw.raw_pattern
    if pattern is None:
        return ""
    desc = raw.color_desc.decode("ascii", errors="replace")
    return "/".join(desc[int(pattern[y, x])] for y in range(pattern.shape[0]) for x in range(pattern.shape[1]))


def inspect_file(path):
    with path.open("rb") as handle:
        tags = exifread.process_file(handle, details=False)

    with rawpy.imread(str(path)) as raw:
        pixels = raw.raw_image_visible.astype(np.float32)
        white = float(raw.white_level)
        black_levels = [float(value) for value in raw.black_level_per_channel]
        usable = pixels > max(black_levels)
        saturated = pixels >= white
        return {
            "filename": path.name,
            "viewpoint": path.parent.name,
            "shutter_seconds": numeric_tag(tags, "EXIF ExposureTime", "Image ExposureTime"),
            "iso": numeric_tag(tags, "EXIF ISOSpeedRatings", "Image ISOSpeedRatings"),
            "aperture": numeric_tag(tags, "EXIF FNumber", "EXIF FNumber"),
            "raw_width": raw.sizes.raw_width,
            "raw_height": raw.sizes.raw_height,
            "visible_width": raw.sizes.width,
            "visible_height": raw.sizes.height,
            "dtype": str(raw.raw_image_visible.dtype),
            "black_level_per_channel": ";".join(f"{value:g}" for value in black_levels),
            "white_level": white,
            "cfa_pattern": raw_pattern(raw),
            "color_desc": raw.color_desc.decode("ascii", errors="replace"),
            "camera_make": tag_value(tags, "Image Make"),
            "camera_model": tag_value(tags, "Image Model"),
            "raw_min": float(pixels.min()),
            "raw_max": float(pixels.max()),
            "raw_mean": float(pixels.mean()),
            "usable_fraction": float(usable.mean()),
            "saturated_fraction": float(saturated.mean()),
            "raw_sensor_data": True,
        }


def write_report(rows, output):
    output.parent.mkdir(parents=True, exist_ok=True)
    fields = list(rows[0]) if rows else []
    with output.open("w", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)

    report = output.with_suffix(".md")
    with report.open("w") as handle:
        handle.write("# RAW Capture Metadata\n\n")
        handle.write(f"Inspected {len(rows)} DNG files using rawpy and ExifRead.\n\n")
        handle.write("| View | File | Exposure (s) | ISO | Aperture | RAW size | White | Saturated |\n")
        handle.write("| --- | --- | ---: | ---: | ---: | --- | ---: | ---: |\n")
        for row in rows:
            handle.write(
                f"| {row['viewpoint']} | {row['filename']} | {row['shutter_seconds']} | "
                f"{row['iso']} | {row['aperture']} | {row['raw_width']}x{row['raw_height']} | "
                f"{row['white_level']} | {row['saturated_fraction']:.6f} |\n"
            )
        handle.write("\n## Notes\n\n")
        handle.write("- Measurements are read from the RAW sensor plane, not embedded JPEG previews.\n")
        handle.write("- Saturation is measured against rawpy's reported white level.\n")
        handle.write("- Exposure and ISO values are used for radiometric normalization.\n")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, required=True, help="Extracted capture directory")
    parser.add_argument("--output", type=Path, required=True)
    options = parser.parse_args()
    paths = sorted(options.input.glob("view_*/*.dng"))
    if not paths:
        raise SystemExit(f"no DNG files found under {options.input}")
    rows = [inspect_file(path) for path in paths]
    write_report(rows, options.output)
    for row in rows:
        print(f"{row['viewpoint']}/{row['filename']}: {row['shutter_seconds']}s ISO {row['iso']} "
              f"{row['raw_width']}x{row['raw_height']} saturated={row['saturated_fraction']:.6f}")


if __name__ == "__main__":
    main()
