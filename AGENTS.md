# AGENTS.md — GardenOfEdenVRExtended

GardenOfEdenVRExtended is a Fallout 4 VR F4SE plugin that implements Garden of Eden Papyrus Script Extender natives the VR port of Garden of Eden does not register. It binds them to the `GardenOfEden`, `GardenOfEden2`, `GardenOfEden3` and `GardenOfEdenEvents` scripts that the VR port ships, so it runs beside that port and needs it installed. Garden of Eden itself is closed source; this plugin contains no code from it.

- Owns: the natives listed in `README.md` and the `OnPipBoyLightChange` native event. Of the natives the VR port also registers, it replaces only `GetEquippedWeaponLoadedAmmoCount`, whose port version crashes in VR; binding any other port native here would replace that one too.
- Layout: `src/Plugin.cpp` (Query/Load, F4SE messages), `src/Natives.cpp` (Papyrus natives and binding), `src/NativeEvents.cpp` (event registry and the `PipboyLightEvent` sink), `src/LoadedAmmo.cpp` (loaded-round count through hardcoded, byte-checked engine functions).
- Build and deploy: `cmake --preset custom-fast`, then `cmake --build build-fast --config Release`. Deploys `GardenOfEdenVRExtended.dll` and its PDB to `F4SE/Plugins` under the mod folder set by `COPY_PLUGIN_BASE_PATH` in `CMakeUserPresets.json`.
- Tests: `cmake --build build-fast --config Release --target build_tests`, then `ctest --test-dir build-fast -C Release --output-on-failure`.
- Runtime identity: DLL and F4SE registration `GardenOfEdenVRExtended`; log `Documents\My Games\Fallout4VR\F4SE\GardenOfEdenVRExtended.log`.

Invariants:

- Every native is bound not callable from tasklets, so it runs on the main thread. The event registry relies on that and has no lock.
- A replaced port native wins only because F4SE loads `GardenOfEdenVRExtended.dll` after `GardenOfEdenPapyrusExtenderVR.dll` and binds Papyrus functions in that order. The log line "GetEquippedWeaponLoadedAmmoCount served by GardenOfEdenVRExtended" confirms it in a session.
- Hardcoded engine addresses are checked against their live bytes once at load; on a mismatch the native returns 0 and never calls the engine.
- Native event registrations are cleared before every save load (`kPreLoadGame`), as Garden of Eden documents; scripts re-register from `OnPlayerLoadGame`.
- Engine functions are reached through Address Library IDs and CommonLibF4VR declarations that were checked against `Fallout4VR.exe` 1.2.72 (README, "Engine functions"). Re-check them before relying on a different executable.
