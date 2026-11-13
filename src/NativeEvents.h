#pragma once

// Garden of Eden native-event registrations (GardenOfEdenEvents.RegisterForNativeEvent and friends).
//
// Thread model: every entry point runs on the main thread. The registration natives are bound as
// not callable from tasklets, so the VM runs them on the main thread; PipboyLightEvent is sent by
// PlayerCharacter::ShowPipboyLight on the main thread; F4SE messages arrive on the main thread.
// The registry therefore has no lock.
//
// Lifetime: registrations live in memory only and are cleared before every save load, as Garden of
// Eden documents, so scripts re-register from OnPlayerLoadGame.
namespace goevr::events
{
    enum class RegisterResult
    {
        kRegistered,
        kAlreadyRegistered,
        kUnsupportedEvent,
        kInvalidScript,
    };

    RegisterResult registerScript(std::string_view a_script, std::string_view a_event);
    bool unregisterScript(std::string_view a_script, std::string_view a_event);
    bool unregisterScriptFromAll(std::string_view a_script);

    // Registers the engine event sinks. Call once the game data is ready.
    bool installSinks();

    // Drops every registration; called before a save is loaded.
    void clearRegistrations();
}
