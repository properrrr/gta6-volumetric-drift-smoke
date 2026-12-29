# Volumetric Drift Smoke · Proper NoRR v2.3.0-proper.1

Based on [Volumetric Drift Smoke 2.3 by robin00795](https://github.com/robin00795/gta6-volumetric-drift-smoke). All credit for the original GTA VI plugin and volumetric simulation goes to robin00795.

> [!WARNING]
> **Delete the old `fumee_drift.asi` from your plugins folder before installing `fumee_drift_proper.asi`.** Loading both can cause conflicts. Close the game first and keep any backup outside the plugins folder.

### Changes by Proper

- VItal 2.5.0 recognizes `fumee_drift_proper.asi` separately from the original plugin. No VItal update is required.
- Use DLSS with Ray Reconstruction on or off. The VISE camera fallback keeps smoke aligned during camera orbits.
- Choose Performance, Balanced, Ultra or Custom. Balanced reduces smoke resolution and pressure solver work while retaining the original emission and opacity settings.
- Reduce work for fading, distant and off-screen smoke.
- Configure the plugin in English with live INI reloading and optional camera diagnostics.

### Install or upgrade

Back up your settings and copy `fumee_drift_proper.asi` and `fumee_drift.ini` into the VISE plugins folder. If you already installed the earlier Proper build of this same prerelease, simply rename that ASI instead and keep your INI. Replace the INI for the new Balanced default. Use Preset = 3 for the original quality settings.

**Tested in game with Ray Reconstruction both on and off.** Keep DLSS enabled in either mode. Testing used VODKA Continued 1.1.4 with Native Render and an RTX 4090. FPS impact varies by scene.
