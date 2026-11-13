#include "PCH.h"
#include "NativeEvents.h"

#include <RE/Bethesda/SendPapyrusEvent.h>

namespace goevr::events
{
    namespace
    {
        // Garden of Eden event name and the global Papyrus function it calls on each registered script:
        //   Function OnPipBoyLightChange(bool abFlashlightOn) Global
        constexpr std::string_view kPipboyLightEvent = "OnPipBoyLightChange";

        bool equalsIgnoreCase(std::string_view a_left, std::string_view a_right)
        {
            return std::ranges::equal(a_left, a_right, [](char a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
            });
        }

        // BSFixedString is interned case-insensitively, so == compares script names the way Papyrus does.
        std::vector<RE::BSFixedString> s_pipboyLightScripts;

        class PipboyLightSink final : public RE::BSTEventSink<RE::PipboyLightEvent>
        {
        public:
            // VR's ShowPipboyLight notifies this source without a value, so the state is read from
            // the player, the same way GardenOfEden.IsPipboyFlashlightOn reads it.
            RE::BSEventNotifyControl ProcessEvent(const RE::PipboyLightEvent&, RE::BSTEventSource<RE::PipboyLightEvent>*) override
            {
                if (s_pipboyLightScripts.empty()) {
                    return RE::BSEventNotifyControl::kContinue;
                }
                auto* player = RE::PlayerCharacter::GetSingleton();
                auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
                if (!player || !vm) {
                    if (!std::exchange(_unavailableLogged, true)) {
                        spdlog::warn("OnPipBoyLightChange not sent: the player or the Papyrus VM is unavailable");
                    }
                    return RE::BSEventNotifyControl::kContinue;
                }
                const bool lightOn = player->IsPipboyLightOn();
                const RE::BSFixedString function{ kPipboyLightEvent };
                const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback{};
                for (const auto& script : s_pipboyLightScripts) {
                    if (!Papyrus::detail::DispatchStaticCall(vm, script, function, callback, lightOn) &&
                        !std::exchange(_dispatchFailedLogged, true)) {
                        spdlog::warn("OnPipBoyLightChange not sent to {}: Papyrus rejected the call", script.c_str());
                    }
                }
                return RE::BSEventNotifyControl::kContinue;
            }

        private:
            bool _unavailableLogged = false;
            bool _dispatchFailedLogged = false;
        };

        PipboyLightSink s_pipboyLightSink;
    }

    RegisterResult registerScript(std::string_view a_script, std::string_view a_event)
    {
        if (a_script.empty()) {
            return RegisterResult::kInvalidScript;
        }
        if (!equalsIgnoreCase(a_event, kPipboyLightEvent)) {
            return RegisterResult::kUnsupportedEvent;
        }
        const RE::BSFixedString script{ a_script };
        if (std::ranges::find(s_pipboyLightScripts, script) != s_pipboyLightScripts.end()) {
            return RegisterResult::kAlreadyRegistered;
        }
        s_pipboyLightScripts.push_back(script);
        spdlog::info("{} registered for {}", a_script, kPipboyLightEvent);
        return RegisterResult::kRegistered;
    }

    bool unregisterScript(std::string_view a_script, std::string_view a_event)
    {
        if (!equalsIgnoreCase(a_event, kPipboyLightEvent)) {
            return false;
        }
        return std::erase(s_pipboyLightScripts, RE::BSFixedString{ a_script }) > 0;
    }

    bool unregisterScriptFromAll(std::string_view a_script)
    {
        return std::erase(s_pipboyLightScripts, RE::BSFixedString{ a_script }) > 0;
    }

    bool installSinks()
    {
        auto* source = RE::PipboyLightEvent::GetEventSource();
        if (!source) {
            spdlog::error("PipboyLightEvent source is unavailable; OnPipBoyLightChange is not sent");
            return false;
        }
        source->RegisterSink(&s_pipboyLightSink);
        spdlog::info("PipboyLightEvent sink registered");
        return true;
    }

    void clearRegistrations()
    {
        s_pipboyLightScripts.clear();
    }
}
