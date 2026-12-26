# Anthology Tactic Compass performance patch

Version: 2026-08-01 / active-module performance patch

## Changes

- Kept the bundled `ui_hud_tcams_compass.script.lua` beta module disabled. The
  active Anomaly loader only discovers `*.script`, and enabling the beta would
  replace the existing UI/MCM behavior.
- Replaced the blocking 65,534-ID pass in `markers.script` with an adaptive
  background pass that starts after loading-screen dismissal and targets 1 ms
  slices.
- Reduced marker rendering from every frame to 30 Hz while preserving camera
  interpolation, distance labels, arrows and all existing MCM categories.
- Cached marker MCM values and moved disabled-category rejection ahead of ALife
  and world-position work.
- Reduced deleted-mapspot validation from every frame to once per second.
- Reduced compass texture-coordinate work to 30 Hz and cached its MCM position.
- Reduced Waveform close scans from 300 ms to 500 ms and prevents its 15 m and
  50 m scans from running in the same frame.
- Compass disable now pauses Waveform scans as well as hiding its UI.
- Added one `[TacticCompass] PERF` diagnostic line every 30 seconds.

## Compatibility and rollback

Only `markers.script`, `compass.script` and `sys_visibility_compass.script` are
overridden. Shared Dot Marks, HUD XML, renderer and PiP files are unchanged.

The original three files are backed up at:

`tools/backups/tactic_compass_pre_perf_20260801`
