# AGENTS.md — GardenOfEdenVRExtended

GardenOfEdenVRExtended is a Fallout 4 VR F4SE plugin that provides Garden of Eden Papyrus Script Extender natives. It ports the MIT-licensed Garden of Eden v8.0 natives (`LICENSE-GardenOfEden.txt`) to VR and adds natives from later Garden of Eden versions, bound to the `GardenOfEden`, `GardenOfEden2`, `GardenOfEden3` and `GardenOfEdenEvents` scripts installed beside it. It replaces the closed VR port of Garden of Eden; the two must not be installed together, because the later-loading DLL would replace natives of the other.

- Owns: the natives listed in `README.md` and the `OnPipBoyLightChange` native event.
- Does not own: the Garden of Eden scripts (`.pex`, `.psc`). They come from Garden of Eden's own release and are not in this repository; their declarations are the signature authority, since the VM refuses a native whose parameters differ from the script.
- Layout: `src/Plugin.cpp` (Query/Load, F4SE messages), `src/Natives.cpp` (natives added after v8.0, and the binding entry point), `src/goe/` (the v8.0 port, one file per area, sharing `Bind.h`), `src/NativeEvents.cpp` (event registry and the `PipboyLightEvent` sink), `src/LoadedAmmo.cpp` (loaded-round count through hardcoded, byte-checked engine functions).
- Build and deploy: `cmake --preset custom-fast`, then `cmake --build build-fast --config Release`. Deploys `GardenOfEdenVRExtended.dll` and its PDB to `F4SE/Plugins` under the mod folder set by `COPY_PLUGIN_BASE_PATH` in `CMakeUserPresets.json`.
- Tests: `cmake --build build-fast --config Release --target build_tests`, then `ctest --test-dir build-fast -C Release --output-on-failure`.
- Runtime identity: DLL and F4SE registration `GardenOfEdenVRExtended`; log `Documents\My Games\Fallout4VR\F4SE\GardenOfEdenVRExtended.log`.

Invariants:

- Every native is bound not callable from tasklets, so it runs on the main thread. The event registry relies on that and has no lock.
- VATS is read at its VR offsets (`src/goe/PlayerNatives.cpp`); `RE::VATS` describes the flat layout and must not be used.
- Hardcoded engine addresses are checked against their live bytes once at load; on a mismatch the native returns 0 and never calls the engine.
- Native event registrations are cleared before every save load (`kPreLoadGame`), as Garden of Eden documents; scripts re-register from `OnPlayerLoadGame`.
- Engine functions, vtable slots and layouts were checked against `Fallout4VR.exe` 1.2.72 (README, "Engine functions"). Re-check them before relying on a different executable.
