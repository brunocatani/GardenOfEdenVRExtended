# Garden of Eden VR Extended

An F4SE plugin that provides Garden of Eden Papyrus Script Extender functions in Fallout 4 VR. It ports the natives of Garden of Eden v8.0, whose source is MIT-licensed (`LICENSE-GardenOfEden.txt`), checks each against `Fallout4VR.exe` 1.2.72, and adds functions from later Garden of Eden versions. It binds them to Garden of Eden's `GardenOfEden`, `GardenOfEden2`, `GardenOfEden3` and `GardenOfEdenEvents` scripts, which are installed with it. It replaces the closed VR port of Garden of Eden: install one or the other, not both.

**Garden of Eden VR Extended is a personal mod.** The author will not release it on Nexus Mods, so do not expect it there: what is in this repository is all that is provided. It has no packaged release and no support, and you build and use it at your own risk. You may use its code in your own mods. You may not release it, or bundle it into your own mod, mod list or pack, without the author's explicit permission. See [License](#license).

## Functions

Signatures follow the `GardenOfEden*.psc` scripts installed with the plugin. A script function this plugin does not bind fails with Papyrus's unbound-native error.

### Ported from v8.0 (`src/goe`)

| Area | Functions |
| --- | --- |
| Records | Effect shader, camera shot, projectile, explosion, light, hazard, door, activator, container, talking activator, book, static, movable static, idle marker, holotape, ammo, furniture, actor base, race, encounter zone, location, cell, image space modifier, message, perk, sound category, topic info, idle, scene, outfit, form list, faction, quest and package getters, plus `SetShortName` |
| Terminals (`GardenOfEden2`) | `GetHeaderText`, `GetWelcomeText`, `GetNthBodyText`, `GetNthMenuItemItemText`, `GetNthMenuItemResponseText`, `GetNthMenuItemDisplayText`, `GetNthMenuItemSubmenu`; menu items are found by their ID, body texts by a 1-based index |
| Quest aliases | the 24 `GetAlias...` flag getters, `GetAliasName`, `GetLinkedExternalAliasID`, `GetAliasExternalQuestHexFormID` |
| References | `IsTalking`, `IsFloating`, dialogue stop/pause/resume, size, light update, `RemoveAllObjectsWorn`, `ClampToGround`, `InitHavok`, inventory reset and destroy, `GetInventoryItemCount`, `HasKeywordInArray`, form checks |
| Actors | eye level, pick up, created packages, alpha, speaking archetype, potions, Havok reset, weapon state, killer, editor location, AI target, follow target, package data, furniture, animation speed, equipped weapon ammo, loaded count and silent reload, `GetMagicEffects`, `GetSex` |
| Player | location, holotape, eye height, chargen race and complexion, HUD and state flags, armor rating, `SetPlayerSneaking`, VATS critical charge and counts |
| VATS | target, attacker, mysterious stranger, state flags, time slowdowns, `GetVATSMode` |
| Actor search | `FindActors`, `ProcessActors`, `GetNearbyHostiles`, including the combat-target, name, return-mode, return-order and process-level filters of later versions |
| Strings | `IntToHex`, `SubStr`, `StrLength`, `StrFind` (with case sensitivity) |

Differences from v8.0:

- Fixed: `GetAlphaTestEndTime`, `GetAnimFileName` and `GetExplosionInnerRadius` returned other fields; alias lookups read past the alias array; the level filter of the actor search accepted an actor that passed either bound; `SubStr` threw on a start past the end; `IntToHex` returned nothing for negative values (light-plugin FormIDs).
- `GetInventoryItemCount` returns the highest 1-based item index (the number of item stacks), as the installed script documents.
- `GetVATSPlaybackTime`, `GetVATSCommandTime` and `GetVATSCastingAfterKillDelay` return 0: VR VATS has no kill camera and keeps none of these values.
- Not provided: v8.0 natives the installed scripts no longer declare (`GetInventoryItemFormID`, `GetInventoryItemIndexByFormID`, `GetInventoryItemIndexByHexFormID`, `GetInventoryItemDisplayName`, `ChangeInventoryItemDisplayName`, `RemoveInventoryItemDisplayName`, `GetQuestTopics`, `GetNthMenuItemID`).

### Added (`src/Natives.cpp`)

| Script | Function | Behaviour |
| --- | --- | --- |
| `GardenOfEden` | `IsPipboyFlashlightOn()` | True while the Pip-Boy light is on. |
| `GardenOfEden` | `GetDetectionLevel(Actor)` | Highest detection level any living nearby (high-process) actor has of the actor; -1000 when none detects it. |
| `GardenOfEden` | `GetEquippedWeaponLoadedAmmoCount(Actor)` | Rounds loaded in the actor's equipped weapon; 0 without one. |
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
| Record layouts | form factories | every form class read allocates the size CommonLibF4VR asserts |
| `TESObjectREFR`, `TESPackage`, `BGSBaseAlias` virtuals | vtable slots | VR slot bodies match the flat game's |
| `Actor` virtuals | vtable slots | three slots higher in VR from `0xD1` on (VR-only virtuals); bodies match the flat game's |
| `Actor::ReloadWeapon` | vtable slot `0xF0` | takes the equip index by value in R8D |
| `Actor::GetLevel`, `TESNPC::GetSex`, `Actor::GetHostileToActor`, `TESObjectREFR::GetDisplayFullName` | Address Library | VR bodies match the flat game's |
| `ActiveEffectList` walk | `0xCB2BF0` | the engine holds the list's iteration count at `0x18` around every walk; `GetMagicEffects` does the same |
| VATS singleton | `0x5945B58` | mode `0x38`; target, attacker and stranger `0x90`, `0xB8`, `0xC0`; state flags `0xF0`-`0xF5` (constructor `0x141064189`, destructor `0x1410642D0`, mode setter `0x141064F60`) |
| VATS camera playback time | `0x1404C3160` | the engine's `GetCameraPlaybackTime` condition is a stub in VR |
| Terminal menu item types | `Fallout4.esm` | type 4 holds a submenu terminal, type 8 display text |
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

## Credits

- **GELUXRUM** and **LarannKiar** for Garden of Eden Papyrus Script Extender, whose v8.0 natives this plugin ports and whose scripts it binds to.
- The **F4SE team** and the **CommonLibF4 and CommonLibF4VR maintainers**.

## License

[Personal Mod License](LICENSE): the GNU GPL v3's terms with two added rules. In short:

- You may read, build, run and change Garden of Eden VR Extended for yourself.
- You may copy parts of its code into a different mod of your own. Those parts are then under the GNU GPL v3.
- You may not release Garden of Eden VR Extended, a build of it or a renamed or repackaged version of it, on Nexus Mods or any other mod site, mod list, collection or pack, without the author's explicit permission.
- You may not bundle it into your own mod, mod list or pack without that permission. Name it as a requirement and link to this repository.

The license text decides; this summary does not replace it.

The natives ported from Garden of Eden v8.0 (`src/goe`) come from MIT-licensed source; its notice is kept in [LICENSE-GardenOfEden.txt](LICENSE-GardenOfEden.txt).
