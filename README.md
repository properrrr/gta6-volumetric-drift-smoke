# Volumetric Drift Smoke · Proper NoRR

**Original GTA VI mod by [robin00795](https://github.com/robin00795/gta6-volumetric-drift-smoke)** · Unofficial fork by [Proper](https://github.com/properrrr)

Get volumetric tire smoke during drifts and burnouts with **DLSS enabled and Ray Reconstruction on or off**. The original 3D smoke simulation, lighting, tire swirls and interaction with traffic are the work of robin00795.

> [!WARNING]
> **Delete the old `fumee_drift.asi` from your plugins folder before installing `fumee_drift_proper.asi`.** Loading both can cause conflicts. Close the game first and keep any backup outside the plugins folder.

## What Proper changed

- **[VItal 2.5.0](https://github.com/properrrr/VItal) compatibility.** The new filename lets VItal track this fork separately from the original mod without a VItal update.
- **Ray Reconstruction is optional.** When DLSS omits its camera matrices, the plugin uses the VISE camera. Rotation uses radians so the smoke follows the rear wheels as you orbit the car.
- **Three quality presets plus Custom.** Balanced lowers the smoke buffer scale from 66.7% to 55% and uses 16 pressure solver passes instead of 24 during active drifts.
- **Less work as smoke fades.** Performance and Balanced reduce solver passes after 1.5 and 4 seconds without new smoke. Distant smoke uses wider sampling steps while the tire area retains fine detail.
- **Visibility checks.** The renderer skips off-screen smoke volumes and skips depth filtering in empty parts of the image.
- **English settings and logs.** Edit the INI while playing. Old French keys still work, with English keys taking priority. Stock tire smoke stays enabled until the plugin records a custom smoke frame.

![A roadster drifting through volumetric tire smoke](docs/drift-roadster.webp)

*Original project screenshot by robin00795.* [More examples](docs/) · [Changes by version](CHANGELOG.md) · [Original project](https://github.com/robin00795/gta6-volumetric-drift-smoke)

## Installation

**Tested in game with Ray Reconstruction both on and off.** Keep DLSS enabled in either mode. The test setup used **VODKA Continued 1.1.4**, Native Render, VISE and an NVIDIA RTX 4090. Other configurations may behave differently.

1. Close the game. Download the packaged ZIP from [Releases](https://github.com/properrrr/gta6-volumetric-drift-smoke/releases). GitHub source archives do not contain the compiled plugin.
2. Move previous smoke files outside the plugins folder, including any `fumee_drift.asi` or `fumee_drift_detour.asi`. Back up your INI if you customized it.
3. Copy `fumee_drift_proper.asi` and `fumee_drift.ini` from the ZIP's `plugins` folder into your VISE `plugins` folder beside `vise_core.dll`.
4. Enable DLSS. To use NoRR mode, turn Ray Reconstruction off. Enter a vehicle, allow about 45 seconds for initialization, then do a sustained burnout.

**Optional Windows helpers** — Run `Install.bat` from the extracted package and point it to the game folder. It stops if either smoke file already exists. With the game closed, `Uninstall.bat` moves the plugin and INI into a backup folder after confirmation. You can also remove the two files manually and restore your original backup.

## VItal 2.5.0 detection

Already using **Proper NoRR v2.3.0-proper.1** from before the filename change? Close the game and **rename** your existing `fumee_drift.asi` to `fumee_drift_proper.asi` instead of reinstalling. Keep `fumee_drift.ini` unchanged. This shortcut applies only to the earlier Proper prerelease. If you use robin00795’s original build, follow the installation steps above.

Run **Check for updates** in VItal. The published plugin appears as **Volumetric Drift Smoke - Proper NoRR (Fork)**. If VItal has cached an older registry, allow up to 24 hours and scan again.

## Choose a preset

Edit `Preset` in [fumee_drift.ini](package/plugins/fumee_drift.ini) and save. The plugin reloads the file while the game runs.

| Preset | Mode | Smoke scale | Ray steps | Distance | Active solver passes | Idle timeout |
|---|---|---:|---:|---:|---:|---:|
| 1 | Performance | 45% | 64 | 45 m | 12 | 9 s |
| **2** | **Balanced (default)** | **55%** | **80** | **60 m** | **16** | **12 s** |
| 3 | Ultra | 66.7% | 112 | 80 m | 24 | 20 s |
| 0 | Custom | INI | INI | INI | INI | INI |

The scale applies to each dimension of the DLSS input. Lower settings can soften smoke and shorten trails. Ultra uses the original quality values. No controlled FPS comparison is available.

## Troubleshooting

Check `plugins/fumee_drift.log` before restarting the game. Each launch replaces the log.

| Log message | Meaning |
|---|---|
| `DLSS fallback hook active` | The alternative DLSS connection succeeded. |
| `NoRR: VISE camera active` | The plugin is using the fallback camera. |
| `DLSS matrices available` | The game supplied its camera through DLSS. |
| `smoke commands recorded` | The renderer submitted smoke work to the command list. |
| `DLSS unavailable` | Check DLSS settings and the active renderer. |

For alignment issues, set `CameraDiagnostics = 1`, rotate the camera around the car and save the log. Include your renderer, VISE version and preset with the log when reporting an issue.

## Build from source

Use Visual Studio x64 Native Tools with the Windows SDK, VISE SDK headers, Git Bash and DXC. Set `VISE_SDK` to the SDK include folder. Put `dxc` on PATH or set `DXC` to its executable.

1. Run `bash src/shaders.sh` to generate the 18 shader headers.
2. In the x64 Native Tools prompt, run `src\build.bat`. The plugin is written to `src\output\fumee_drift_proper.asi`.
3. Copy the plugin to `package\plugins` and archive the contents of `package`. Keep the MinHook notice with the distribution.

The optional `src\build.bat tests` builds a mock host and mock DLSS library for isolated testing. Never put mock libraries in the game folder.

## Credits

- **[robin00795](https://github.com/robin00795)** created the original GTA VI plugin, ported the simulation, and supplied the screenshots. This fork builds on [upstream 2.3](https://github.com/robin00795/gta6-volumetric-drift-smoke/tree/5475a26e745060f98eea6bafa06f45ecb79d3110).
- The upstream project credits *Volumetric Drift Smoke* for Cyberpunk 2077 as the basis of the simulation.
- [MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu is included under its [BSD license](src/minhook/LICENSE.txt).
- **Proper** maintains the NoRR camera fallback, performance tuning, English configuration and diagnostics in this fork.
