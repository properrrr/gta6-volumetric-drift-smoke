# Changelog

## 2.3.0-proper.1 · Prerelease

Proper's first fork of [robin00795's 2.3 release](https://github.com/robin00795/gta6-volumetric-drift-smoke/releases).

- Rename the plugin to `fumee_drift_proper.asi` for VItal 2.5.0 detection. Remove the old `fumee_drift.asi` before installing. The configuration remains `fumee_drift.ini`.
- Use the VISE camera when DLSS does not provide camera matrices. Correct rotation during camera orbits and use the active render aspect ratio.
- Add Performance, Balanced, Ultra and Custom presets. Default to Balanced with the supplied English INI.
- Reduce pressure solver work as smoke dissipates, increase distant sampling intervals, skip fully off-screen rendering and avoid depth filtering on empty pixels.
- Delay stock particle suppression until a custom smoke frame is recorded.
- Add English logs, optional wheel projection diagnostics and a fork-specific Windows version resource.

## Original history by robin00795

### 2.3
- Refined inside tire swirl, added nearby traffic interaction and supported the Vodka installation layout.

### 2.2
- Added volumetric tire sidewall swirls and prevented smoke from passing through the bodywork.

### 2.1
- Improved wisps, gradual buildup and tire rotation effects.

### 2.0
- Introduced volumetric smoke through LMB's DLSS pipeline and replaced the original tire particles.
