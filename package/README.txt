Volumetric Drift Smoke | Proper NoRR | 2.3.0-proper.1
Original GTA VI mod by robin00795
https://github.com/robin00795/gta6-volumetric-drift-smoke
NoRR camera support, performance presets and English configuration by Proper
https://github.com/properrrr/gta6-volumetric-drift-smoke
Original simulation based on Volumetric Drift Smoke for Cyberpunk 2077.
MinHook by Tsuda Kageyu. See MinHook.txt for the BSD notice.

INSTALL OR UPGRADE
Close the game. Move any existing fumee_drift.asi, fumee_drift_detour.asi,
fumee_drift_proper.asi and fumee_drift.ini outside plugins as a backup.
Copy plugins/fumee_drift_proper.asi and plugins/fumee_drift.ini into the
VISE plugins folder, or run Install.bat from this extracted folder.
Keep only one smoke ASI installed. The INI and log names are unchanged.
Enable DLSS. Ray Reconstruction can be on or off.

Already using the Proper v2.3.0-proper.1 prerelease? You can simply rename
its fumee_drift.asi to fumee_drift_proper.asi and keep your existing INI.
This filename lets VItal 2.5.0 distinguish the fork from the original.
Do not rename the original robin00795 build to the fork's filename.
To roll back, remove the Proper plugin and restore your backup.

SELECT QUALITY
Edit Preset in plugins/fumee_drift.ini. Save to reload in game.
                    Scale    Rays   Distance   Solver   Idle   Adaptive
1  Performance       45%      64      45 m       12      9 s      on
2  Balanced          55%      80      60 m       16     12 s      on
3  Ultra           66.7%     112      80 m       24     20 s      off
0  Custom uses the seven settings under Custom quality in the INI.

Ultra uses original quality values with updated rendering changes. Adaptive
reduces solver iterations after 1.5 and 4 seconds without emission and
increases ray spacing from 9 to 22 meters. All modes skip rendering when
the smoke box is outside the view, skip empty-pixel depth filtering and
reuse the distance-sorted traffic list. Smoke can look softer at low settings.
A shorter idle timeout may cut off lingering smoke. Camera rotation uses radians.

TEST
After the DLSS hook initializes (allow 45 seconds), do a sustained burnout
then drift and orbit the camera. Compare the same vehicle, location, view
and settings on Ultra and Balanced. Let old smoke clear between runs.
Check frame time and FPS in your usual overlay. For a direct version comparison
use the original smoke files for the baseline. No in-game benchmark yet.
The plugin log records the preset, smoke buffer size and CPU recording time.
CameraDiagnostics = 1 turns on occasional rear-wheel alignment logs.
