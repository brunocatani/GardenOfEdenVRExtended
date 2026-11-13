# Garden of Eden VR Extended

An F4SE plugin for Fallout 4 VR that adds Garden of Eden Papyrus Script Extender functions the VR port of Garden of Eden does not provide. Install it together with that VR port (and its requirements); the scripts it extends come from the port.

## Functions

| Script | Function | Behaviour |
| --- | --- | --- |
| `GardenOfEden` | `IsPipboyFlashlightOn()` | True while the Pip-Boy light is on. |
| `GardenOfEden` | `GetDetectionLevel(Actor)` | Highest detection level any living nearby (high-process) actor has of the actor; -1000 when none detects it. |
| `GardenOfEden` | `GetEquippedWeaponLoadedAmmoCount(Actor)` | Rounds loaded in the actor's equipped weapon; 0 without one. Replaces the VR port's version, which crashes the game when called on the player. |
| `GardenOfEden` | `IsTakingRadDamageFromActiveEffect(Actor)` | True while an active magic effect deals radiation damage to the actor. |
| `GardenOfEden2` | `AreHostileActorsNear()` | The game's own fast-travel test for nearby hostiles. |
| `GardenOfEden2` | `ForceTransitionToIdle(Actor, Bool abUpdate3D, Float afDelta)` | Stops the actor's current idle at once; with `abUpdate3D` it also advances the actor's animation by `afDelta`. |
| `GardenOfEden3` | `UpdateAnimation(ObjectReference, Float afDelta)` | Advances the reference's animation by `afDelta` seconds. |
| `GardenOfEdenEvents` | `RegisterForNativeEvent`, `UnregisterForNativeEvent`, `UnregisterForAllNativeEvents` | Supports the `OnPipBoyLightChange` event: each registered script's global `OnPipBoyLightChange(Bool abFlashlightOn)` is called when the Pip-Boy light is switched. Other event names are refused (the call returns false and is logged once). |

Registrations are kept in memory only and are removed before a save loads, so scripts register again from `OnPlayerLoadGame`, as Garden of Eden requires.

## Engine functions

Checked in `Fallout4VR.exe` 1.2.72:

| Use | Address | Evidence |
| --- | --- | --- |
| `PlayerCharacter::IsPipboyLightOn` | `0xF27790` | tests the Pip-Boy light pointer at `0x10A8` |
| `ProcessLists` singleton | `0x5930968` | passed to `AreHostileActorsNear` by the fast-travel check `0xF05190` |
| `ProcessLists::AreHostileActorsNear` | `0xF8BEF0` | walks `highActorHandles` (`0x40`), skips dead actors (vtable `0xC0`) |
| `MagicTarget::IsTakingRadDamageFromActiveEffect` | `0xCB2BF0` | called on actor + `0x110` by `0xF05190` |
| `Actor::RequestDetectionLevel` | `0xDFB270` | returns -1000 without a high process |
| `AIProcess::StopCurrentIdle` | `0xE89B90` | |
| `TESObjectREFR::UpdateAnimation` | vtable slot `0x9F` | takes the delta in XMM1 in the reference, actor and player vtables |
| `PipboyLightEvent` source | `0x5AC7F20` | notified by `PlayerCharacter::ShowPipboyLight` `0xF277B0` |
| `Actor::GetWeaponEquipIndex` | `0xE50E70` | no Address Library ID; first 14 bytes checked at load |
| `Actor::GetCurrentAmmoCount` | `0xDDF690` | forwards to the AIProcess at actor + `0x300`, returns an integer; first 14 bytes checked at load |

## Building

Needs CommonLibF4VR and vcpkg. Configure with `cmake --preset custom-fast` after copying `CMakeUserPresets.json.template` to `CMakeUserPresets.json` and setting the CommonLibF4VR path and the mod folder, then build with `cmake --build build-fast --config Release`.
