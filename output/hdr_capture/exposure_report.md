# RAW Capture Metadata

Inspected 10 DNG files using rawpy and ExifRead.

| View | File | Exposure (s) | ISO | Aperture | RAW size | White | Saturated |
| --- | --- | ---: | ---: | ---: | --- | ---: | ---: |
| view_A | APC_0015.dng | 0.5 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.041096 |
| view_A | APC_0016.dng | 0.1 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.002491 |
| view_A | APC_0017.dng | 0.025 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.000346 |
| view_A | APC_0018.dng | 0.00625 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.000133 |
| view_B | APC_0023.dng | 0.5 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.129955 |
| view_B | APC_0025.dng | 0.025 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.001734 |
| view_B | APC_0026.dng | 0.00625 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.000105 |
| view_B | APC_0027.dng | 0.0015625 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.000000 |
| view_B | APC_0028.dng | 0.000625 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.000000 |
| view_B | APC_0029.dng | 0.0003125 | 64.0 | 1.5 | 4032x3024 | 4095.0 | 0.000000 |

## Notes

- Measurements are read from the RAW sensor plane, not embedded JPEG previews.
- Saturation is measured against rawpy's reported white level.
- Exposure and ISO values are used for radiometric normalization.
