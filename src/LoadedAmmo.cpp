#include "PCH.h"
#include "LoadedAmmo.h"

namespace goevr::ammo
{
    namespace
    {
        // Actor::GetWeaponEquipIndex(Actor*, BGSEquipIndex* out, const BGSObjectInstance* instance)
        // reads instance->object and instance->instanceData; a null object selects the weapon the
        // actor has equipped. It writes the engine's "no index" value when the actor has no process.
        constexpr std::uintptr_t kGetWeaponEquipIndex = 0xE50E70;
        constexpr std::array<std::uint8_t, 14> kGetWeaponEquipIndexBytes{
            0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x50
        };

        // Actor::GetCurrentAmmoCount(Actor*, BGSEquipIndex) forwards to the actor's AIProcess
        // (+0x300) and returns the equipped item's loaded count as an integer, 0 without a process
        // or without an item at that index.
        constexpr std::uintptr_t kGetCurrentAmmoCount = 0xDDF690;
        constexpr std::array<std::uint8_t, 14> kGetCurrentAmmoCountBytes{
            0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x89, 0x00, 0x03, 0x00, 0x00, 0x48, 0x85, 0xC9
        };

        struct ObjectInstance
        {
            const void* object = nullptr;
            const void* instanceData = nullptr;
        };

        // BGSEquipIndex is a 32-bit index; the engine passes it by value in a register, which CommonLib's
        // BGSEquipIndex (user-declared destructor) would not be, so the raw value is used.
        using GetWeaponEquipIndex_t = void (*)(RE::Actor*, std::uint32_t*, const ObjectInstance*);
        using GetCurrentAmmoCount_t = std::uint32_t (*)(RE::Actor*, std::uint32_t);

        // Written once by verifyEngineCode during F4SEPlugin_Load, before Papyrus can call
        // loadedAmmoCount, and only read afterwards.
        bool s_engineCodeVerified = false;

        template <std::size_t N>
        bool bytesMatch(std::uintptr_t a_rva, const std::array<std::uint8_t, N>& a_expected)
        {
            const auto* live = reinterpret_cast<const std::uint8_t*>(REL::Module::get().base() + a_rva);
            return std::memcmp(live, a_expected.data(), N) == 0;
        }
    }

    bool verifyEngineCode()
    {
        const bool equipIndex = bytesMatch(kGetWeaponEquipIndex, kGetWeaponEquipIndexBytes);
        const bool ammoCount = bytesMatch(kGetCurrentAmmoCount, kGetCurrentAmmoCountBytes);
        s_engineCodeVerified = equipIndex && ammoCount;
        if (!s_engineCodeVerified) {
            spdlog::error("Loaded-ammo engine code differs (GetWeaponEquipIndex {}, GetCurrentAmmoCount {}); "
                          "GetEquippedWeaponLoadedAmmoCount returns 0",
                equipIndex ? "ok" : "changed", ammoCount ? "ok" : "changed");
        }
        return s_engineCodeVerified;
    }

    std::int32_t loadedAmmoCount(RE::Actor* a_actor)
    {
        if (!s_engineCodeVerified || !a_actor) {
            return 0;
        }
        static const REL::Relocation<GetWeaponEquipIndex_t> getWeaponEquipIndex{ REL::Offset(kGetWeaponEquipIndex) };
        static const REL::Relocation<GetCurrentAmmoCount_t> getCurrentAmmoCount{ REL::Offset(kGetCurrentAmmoCount) };
        std::uint32_t index = 0;
        const ObjectInstance equipped{};
        getWeaponEquipIndex(a_actor, &index, &equipped);
        return static_cast<std::int32_t>(getCurrentAmmoCount(a_actor, index));
    }
}
