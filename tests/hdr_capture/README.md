# HDR Capture Tests

Run the synthetic HDR capture tests from the repository root:

```bash
python3 -m unittest discover -s tests/hdr_capture -p 'test_*.py'
```

The tests cover exposure normalization, saturated-pixel rejection,
mirror-ball direction reconstruction, equirectangular seam behavior, and
floating-point Radiance HDR round trips. The real DNG capture is validated by
`scripts/hdr_capture/inspect_metadata.py` and the generated diagnostics under
`output/hdr_capture/`.
