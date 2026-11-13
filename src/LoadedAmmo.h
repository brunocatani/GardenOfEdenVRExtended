#pragma once

// Rounds loaded in an actor's equipped weapon, read through the engine's own functions.
//
// Neither function has an Address Library ID for Fallout4VR.exe 1.2.72, so their RVAs are
// hardcoded and their first bytes are checked once at plugin load. When the check fails,
// loadedAmmoCount returns 0 without calling the engine.
namespace goevr::ammo
{
    // Checks the live bytes of both engine functions; call once from F4SEPlugin_Load.
    bool verifyEngineCode();

    std::int32_t loadedAmmoCount(RE::Actor* a_actor);
}
