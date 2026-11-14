#include "PCH.h"
#include "Natives.h"

#include "LoadedAmmo.h"
#include "NativeEvents.h"
#include "goe/Bind.h"

// Garden of Eden natives for Fallout 4 VR: the v8.0 natives ported in src/goe, plus natives from
// later Garden of Eden versions implemented here. Signatures and return values follow the
// GardenOfEden*.psc declarations this mod ships. Every engine call was checked against
// Fallout4VR.exe 1.2.72 (see README.md, "Engine functions").
namespace goevr
{
    namespace
    {
        // Returned by Actor::RequestDetectionLevel when the detector has no detection data, and by
        // GardenOfEden.GetDetectionLevel when nobody detects the actor.
        constexpr std::int32_t kUndetected = -1000;

        // GardenOfEden.IsPipboyFlashlightOn() -> Bool
        bool isPipboyFlashlightOn(std::monostate)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            return player && player->IsPipboyLightOn();
        }

        // GardenOfEden.GetDetectionLevel(Actor akActor) -> Int
        // Highest detection level any living high-process actor has of akActor; -1000 when none does.
        std::int32_t getDetectionLevel(std::monostate, RE::Actor* a_actor)
        {
            auto* processLists = RE::ProcessLists::GetSingleton();
            if (!a_actor || !processLists) {
                return kUndetected;
            }
            std::int32_t level = kUndetected;
            for (const auto& handle : processLists->highActorHandles) {
                const auto detector = handle.get();
                if (!detector || detector.get() == a_actor || detector->IsDead(false)) {
                    continue;
                }
                level = (std::max)(level, detector->RequestDetectionLevel(a_actor));
            }
            return level;
        }

        // GardenOfEden.GetEquippedWeaponLoadedAmmoCount(Actor akActor) -> Int
        // Replaces the VR port's version, which reads a null array on the player and crashes the
        // game (GardenOfEdenPapyrusExtenderVR.dll+524F1, on equipping the Garmin Foretrex).
        std::int32_t getEquippedWeaponLoadedAmmoCount(std::monostate, RE::Actor* a_actor)
        {
            static bool logged = false;
            if (!std::exchange(logged, true)) {
                spdlog::info("GetEquippedWeaponLoadedAmmoCount served by GardenOfEdenVRExtended");
            }
            return ammo::loadedAmmoCount(a_actor);
        }

        // GardenOfEden.IsTakingRadDamageFromActiveEffect(Actor akActor) -> Bool
        bool isTakingRadDamageFromActiveEffect(std::monostate, RE::Actor* a_actor)
        {
            return a_actor && a_actor->IsTakingRadDamageFromActiveEffect();
        }

        // GardenOfEden2.AreHostileActorsNear() -> Bool
        // The engine's own fast-travel test: a living hostile high-process actor is near the player.
        bool areHostileActorsNear(std::monostate)
        {
            auto* processLists = RE::ProcessLists::GetSingleton();
            return processLists && processLists->AreHostileActorsNear(nullptr);
        }

        // GardenOfEden3.UpdateAnimation(ObjectReference akReference, Float afDelta = 0.2) -> Bool
        bool updateAnimation(std::monostate, RE::TESObjectREFR* a_reference, float a_delta)
        {
            if (!a_reference || !(a_delta >= 0.0F)) {
                return false;
            }
            a_reference->UpdateAnimation(a_delta);
            return true;
        }

        // GardenOfEden2.ForceTransitionToIdle(Actor akActor, Bool abUpdate3D = false, Float afDelta = 0.2) -> Bool
        // Stops the actor's current idle at once; abUpdate3D also advances its animation by afDelta so
        // the stop shows in the same frame.
        bool forceTransitionToIdle(std::monostate, RE::Actor* a_actor, bool a_update3D, float a_delta)
        {
            if (!a_actor || !a_actor->currentProcess) {
                return false;
            }
            a_actor->currentProcess->StopCurrentIdle(a_actor, true, false);
            if (a_update3D) {
                updateAnimation({}, a_actor, a_delta);
            }
            return true;
        }

        // GardenOfEdenEvents.RegisterForNativeEvent(String asScriptName, String asEventName) -> Bool
        bool registerForNativeEvent(std::monostate, std::string a_script, std::string a_event)
        {
            using events::RegisterResult;
            // Bounded by the number of distinct event names scripts ask for.
            static std::set<std::string> unsupportedLogged;
            switch (events::registerScript(a_script, a_event)) {
            case RegisterResult::kRegistered:
            case RegisterResult::kAlreadyRegistered:
                return true;
            case RegisterResult::kUnsupportedEvent:
                if (unsupportedLogged.insert(a_event).second) {
                    spdlog::warn("{} asked for native event {}, which this plugin does not send", a_script, a_event);
                }
                return false;
            case RegisterResult::kInvalidScript:
                return false;
            }
            return false;
        }

        // GardenOfEdenEvents.UnregisterForNativeEvent(String asScriptName, String asEventName) -> Bool
        bool unregisterForNativeEvent(std::monostate, std::string a_script, std::string a_event)
        {
            return events::unregisterScript(a_script, a_event);
        }

        // GardenOfEdenEvents.UnregisterForAllNativeEvents(String asScriptName) -> Bool
        bool unregisterForAllNativeEvents(std::monostate, std::string a_script)
        {
            return events::unregisterScriptFromAll(a_script);
        }
    }

    bool bindNatives(RE::BSScript::IVirtualMachine* a_vm)
    {
        if (!a_vm) {
            return false;
        }
        // Not callable from tasklets: the VM runs each call on the main thread, which the engine
        // reads below and the event registry (NativeEvents.h) require.
        constexpr bool kMainThread = false;
        goe::bindFormNatives(*a_vm);
        goe::bindAliasNatives(*a_vm);
        goe::bindReferenceNatives(*a_vm);
        goe::bindPlayerNatives(*a_vm);
        goe::bindVatsNatives(*a_vm);
        goe::bindSearchNatives(*a_vm);
        goe::bindStringNatives(*a_vm);
        a_vm->BindNativeMethod("GardenOfEden", "IsPipboyFlashlightOn", isPipboyFlashlightOn, kMainThread);
        a_vm->BindNativeMethod("GardenOfEden", "GetDetectionLevel", getDetectionLevel, kMainThread);
        a_vm->BindNativeMethod("GardenOfEden", "IsTakingRadDamageFromActiveEffect", isTakingRadDamageFromActiveEffect, kMainThread);
        a_vm->BindNativeMethod("GardenOfEden", "GetEquippedWeaponLoadedAmmoCount", getEquippedWeaponLoadedAmmoCount, kMainThread);
        a_vm->BindNativeMethod("GardenOfEden2", "AreHostileActorsNear", areHostileActorsNear, kMainThread);
        a_vm->BindNativeMethod("GardenOfEden2", "ForceTransitionToIdle", forceTransitionToIdle, kMainThread);
        a_vm->BindNativeMethod("GardenOfEden3", "UpdateAnimation", updateAnimation, kMainThread);
        a_vm->BindNativeMethod("GardenOfEdenEvents", "RegisterForNativeEvent", registerForNativeEvent, kMainThread);
        a_vm->BindNativeMethod("GardenOfEdenEvents", "UnregisterForNativeEvent", unregisterForNativeEvent, kMainThread);
        a_vm->BindNativeMethod("GardenOfEdenEvents", "UnregisterForAllNativeEvents", unregisterForAllNativeEvents, kMainThread);
        spdlog::info("Garden of Eden natives bound");
        return true;
    }
}
