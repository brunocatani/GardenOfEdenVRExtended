#include "PCH.h"
#include "goe/Bind.h"

// Player and VATS natives. PlayerCharacter fields use CommonLibF4VR's VR layout (offsets asserted
// there). VATS is laid out differently in Fallout4VR.exe 1.2.72 than RE::VATS (a flat-only
// header), so it is read at the VR offsets below.
namespace goevr::goe
{
    namespace
    {
        RE::PlayerCharacter* player()
        {
            return RE::PlayerCharacter::GetSingleton();
        }

        // Binds a no-argument native that reads one PlayerCharacter value; the value type's
        // default when the player does not exist yet.
        template <class Read>
        void bindPlayer(VM& a_vm, const char* a_name, Read)
        {
            a_vm.BindNativeMethod(kGardenOfEden, a_name, +[](std::monostate) {
                using Result = std::invoke_result_t<Read, const RE::PlayerCharacter&>;
                const auto* pc = player();
                return pc ? Read{}(*pc) : Result{};
            }, kMainThread);
        }

        void bindPlayerData(VM& a_vm)
        {
            using P = RE::PlayerCharacter;
            bindPlayer(a_vm, "GetPlayerCurrentLocation", [](const P& p) { return p.currentLocation; });
            bindPlayer(a_vm, "GetPlayerLastPlayedHolotape", [](const P& p) { return p.currHolotape; });
            bindPlayer(a_vm, "GetPlayerEyeHeight", [](const P& p) { return p.eyeHeight; });
            bindPlayer(a_vm, "GetPlayerCharGenRace", [](const P& p) { return p.charGenRace; });
            bindPlayer(a_vm, "GetPlayerFacialComplexityTexture", [](const P& p) { return p.complexion; });
            bindPlayer(a_vm, "GetVATSCriticalCharge", [](const P& p) { return p.vatsCriticalCharge; });
            bindPlayer(a_vm, "GetVATSCriticalCount", [](const P& p) { return toInt(p.vatsCriticalCount); });
            bindPlayer(a_vm, "GetVATSMaxCriticalCount", [](const P& p) { return toInt(p.maxVATSCriticalCount); });
            bindPlayer(a_vm, "GetChargenHUDMode", [](const P& p) { return toInt(p.charGenHUDMode); });
            bindPlayer(a_vm, "GetIsInsideMemoryHUDMode", [](const P& p) { return static_cast<bool>(p.insideMemoryHUDMode); });
            bindPlayer(a_vm, "GetPlayerOverAutoAimTarget", [](const P& p) { return static_cast<bool>(p.overAutoAimTarget); });
            bindPlayer(a_vm, "GetPlayerSleeping", [](const P& p) { return static_cast<bool>(p.isSleeping); });
            bindPlayer(a_vm, "GetGreetingPlayer", [](const P& p) { return static_cast<bool>(p.greetingPlayer); });
            bindPlayer(a_vm, "GetPlayerBeenAttacked", [](const P& p) { return static_cast<bool>(p.beenAttacked); });
            bindPlayer(a_vm, "GetPlayerAIControlledToPos", [](const P& p) { return static_cast<bool>(p.aiControlledToPos); });
            bindPlayer(a_vm, "GetPlayerAIControlledFromPos", [](const P& p) { return static_cast<bool>(p.aiControlledFromPos); });
            bindPlayer(a_vm, "GetPlayerThirdPersonModelShown", [](const P& p) { return static_cast<bool>(p.is3rdPersonModelShown); });
            bindPlayer(a_vm, "GetPlayerIsInCombat", [](const P& p) { return static_cast<bool>(p.playerInCombat); });
            bindPlayer(a_vm, "GetPlayerSprinting", [](const P& p) { return static_cast<bool>(p.sprintToggled); });
            bindPlayer(a_vm, "GetPlayerSayingHello", [](const P& p) { return static_cast<bool>(p.sayingHello); });
            bindPlayer(a_vm, "GetPlayerEverModded", [](const P& p) { return static_cast<bool>(p.everModded); });
            bindPlayer(a_vm, "GetPlayerArmorRating", [](const P& p) { return p.armorRating; });

            a_vm.BindNativeMethod(kGardenOfEden, "Is3rdPersonVisible", +[](std::monostate) {
                auto* pc = player();
                return pc && pc->Is3rdPersonVisible();
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "SetPlayerSneaking", +[](std::monostate, bool a_sneaking) {
                if (auto* pc = player()) {
                    pc->SetSneaking(a_sneaking);
                }
            }, kMainThread);

            // The setters return 0, as GoE's always have; out-of-range values change nothing.
            a_vm.BindNativeMethod(kGardenOfEden, "SetVATSCriticalCharge", +[](std::monostate, float a_value) {
                auto* pc = player();
                if (pc && a_value >= 0.0F && a_value <= 100.0F) {
                    pc->vatsCriticalCharge = a_value;
                }
                return 0.0F;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "SetVATSCriticalCount", +[](std::monostate, std::int32_t a_value) {
                auto* pc = player();
                if (pc && a_value >= 0 && static_cast<std::uint32_t>(a_value) <= pc->maxVATSCriticalCount) {
                    pc->vatsCriticalCount = static_cast<std::uint32_t>(a_value);
                }
                return 0;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "SetVATSMaxCriticalCount", +[](std::monostate, std::int32_t a_value) {
                auto* pc = player();
                if (pc && a_value >= 0 && a_value <= 3) {
                    pc->maxVATSCriticalCount = static_cast<std::uint32_t>(a_value);
                }
                return 0;
            }, kMainThread);
        }

        // Fallout4VR.exe 1.2.72 VATS (Address Library ID 570121 -> 0x5945B58). Offsets come from the
        // VR constructor (0x1410641xx), destructor (0x1410642D0) and mode setter (0x141064F60):
        // mode is compared and stored at 0x38; target, attacker and stranger are reference-counted
        // TESObjectREFR pointers released at 0x90, 0xB8 and 0xC0; the six state bools are stored
        // together at 0xF0-0xF5. killCount, magicTimeSlowdown and playerMagicTimeSlowdown keep the
        // flat offsets 0x80-0x88.
        namespace vats
        {
            constexpr std::size_t kMode = 0x38;
            constexpr std::size_t kMagicTimeSlowdown = 0x84;
            constexpr std::size_t kPlayerMagicTimeSlowdown = 0x88;
            constexpr std::size_t kTarget = 0x90;
            constexpr std::size_t kAttacker = 0xB8;
            constexpr std::size_t kStranger = 0xC0;
            constexpr std::size_t kFirstAttackExecuted = 0xF2;
            constexpr std::size_t kFirstAttackFired = 0xF3;
            constexpr std::size_t kReadyForShutdown = 0xF4;
            constexpr std::size_t kWantsStranger = 0xF5;
            constexpr std::uint32_t kPlaybackMode = 1;

            std::byte* singleton()
            {
                static const REL::Relocation<std::byte**> vats{ REL::ID(570121) };
                return *vats;
            }

            template <class T>
            T& field(std::byte* a_vats, std::size_t a_offset)
            {
                return *reinterpret_cast<T*>(a_vats + a_offset);
            }

            template <class T, std::size_t Offset>
            T read(std::monostate)
            {
                auto* self = singleton();
                return self ? field<T>(self, Offset) : T{};
            }

            template <class T, std::size_t Offset>
            T* readPointer(std::monostate)
            {
                auto* self = singleton();
                return self ? field<RE::NiPointer<T>>(self, Offset).get() : nullptr;
            }
        }

        void bindVats(VM& a_vm)
        {
            using namespace vats;
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSTarget", readPointer<RE::TESObjectREFR, kTarget>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSAttacker", readPointer<RE::Actor, kAttacker>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSMysteriousStranger", readPointer<RE::Actor, kStranger>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "SetVATSMysteriousStranger", +[](std::monostate, RE::Actor* a_stranger) -> RE::Actor* {
                auto* self = singleton();
                if (!self || !a_stranger) {
                    return nullptr;
                }
                auto& stranger = field<RE::NiPointer<RE::Actor>>(self, kStranger);
                stranger.reset(a_stranger);
                return stranger.get();
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSIsFirstAttackExecuted", read<bool, kFirstAttackExecuted>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSIsFirstAttackFired", read<bool, kFirstAttackFired>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSIsReadyForShutdown", read<bool, kReadyForShutdown>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSWantsStranger", read<bool, kWantsStranger>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSMagicTimeSlowdown", read<float, kMagicTimeSlowdown>, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSPlayerMagicTimeSlowdown", read<float, kPlayerMagicTimeSlowdown>, kMainThread);
            // 1 during VATS camera playback, otherwise -1 (psc).
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSMode", +[](std::monostate) {
                return read<std::uint32_t, kMode>({}) == kPlaybackMode ? 1 : -1;
            }, kMainThread);

            // VR VATS has no kill camera: its object keeps no playback timer, command timer or
            // after-kill casting delay (the VR constructor has no counterpart of the flat members),
            // and the engine's own GetCameraPlaybackTime condition is a stub in Fallout4VR.exe
            // (0x1404C3160 returns without a value). These report 0, as that condition does.
            constexpr auto noKillCamera = +[](std::monostate) { return 0.0F; };
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSPlaybackTime", noKillCamera, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSCommandTime", noKillCamera, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetVATSCastingAfterKillDelay", noKillCamera, kMainThread);
        }
    }

    void bindPlayerNatives(VM& a_vm)
    {
        bindPlayerData(a_vm);
    }

    void bindVatsNatives(VM& a_vm)
    {
        bindVats(a_vm);
    }
}
