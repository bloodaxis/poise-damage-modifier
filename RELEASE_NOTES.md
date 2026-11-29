Initial prototype release of Poise Damage Modifier by Bloodaxis.

The ZIP contains `poise-damage-modifier.dll` and its default INI. Place both in an offline DLL mod folder. The multiplier defaults to 1 and can be set from 0 to 100. Mod Settings Menu is optional.

The [repository README](https://github.com/bloodaxis/poise-damage-modifier#readme) contains Windows and Linux build steps and a Python script for comparing executable PE sections with this release.

SHA-256: `e1c402f24303b28cf38581b55177898e01dff46f208d6420cc7874fc1385fb43` (`poise-damage-modifier.zip`).

## v0.2.0

Updated the supported Elden Ring executable profile and SoloParamRepository signature for the current game build. PARAM row records are copied in one bounded read before locating effects 100620 and 100621, reducing per-row process-memory reads. Unsupported executable or PARAM layouts remain fail-closed.

The DLL behavior and INI settings are unchanged. Mod Settings Menu remains optional.

Release asset: `poise-damage-modifier-v0.2.0.zip`.
ZIP SHA-256: `a23990b99688883f0079486cc1f8d17ce402fb9913fdc331c74af867cd48a21a`.
DLL SHA-256: `a9318b81bdabb978c2d0e7cc8dcd429fb1511c33ad63b3182352c917c00620e5`.

## v2.1

Small refactor

Release asset: `poise-damage-modifier-2.1.zip`.
ZIP SHA-256: `f94c17a8e6cc38cfe6f1716c3e60855e883367a107e234e767cc68345581f6f5`.
DLL SHA-256: `1e83adf17cb63d92f44765ea7df75ef690188050b6a8525aa4bfcc9479da65ea`.

## v2.2

Updates and refactor.

Release asset: `poise-damage-modifier-2.2.zip`.
ZIP SHA-256: `44fa6da09d737ea4c962ae087150f39ba4b0cf48fd89df0f16da951cb6a097f0`.
DLL SHA-256: `f233b373f072fd9f7a917471b149412a6ad43fcb5e6206dad3da6352772c47b5`.
