# Volumetric Drift Smoke · Proper NoRR v2.3.0-proper.1

Based on [Volumetric Drift Smoke 2.3 by robin00795](https://github.com/robin00795/gta6-volumetric-drift-smoke). All credit for the original GTA VI plugin and volumetric simulation goes to robin00795.

### Changes by Proper

- Play with DLSS enabled and Ray Reconstruction disabled. The VISE camera fallback keeps smoke aligned during camera orbits.
- Choose Performance, Balanced, Ultra or Custom. Balanced reduces smoke resolution and pressure solver work while retaining the original emission and opacity settings.
- Reduce work for fading, distant and off-screen smoke.
- Configure the plugin in English with live INI reloading and optional camera diagnostics.

### Install or upgrade

Close the game and back up both existing smoke files. Copy the ZIP's plugins folder contents into the VISE plugins folder. Use only one smoke ASI. Replace the INI for the new Balanced default. Use Preset = 3 for the original quality settings.

The Test 3 gameplay build was tested on VODKA Continued 1.1.4 with Native Render and an RTX 4090. This release candidate adds English messages and fork version metadata. FPS impact varies by scene.
