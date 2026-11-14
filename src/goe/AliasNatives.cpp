#include "PCH.h"
#include "goe/Bind.h"

// Quest alias natives. Aliases are looked up by their alias ID among the quest's own aliases;
// v8.0 indexed the alias array with the ID before checking its size, which reads out of bounds
// whenever an ID exceeds the alias count.
namespace goevr::goe
{
    namespace
    {
        using Flag = RE::BGSBaseAlias::FLAGS;

        RE::BGSBaseAlias* findAlias(RE::TESQuest* a_quest, std::int32_t a_aliasID)
        {
            if (!a_quest || a_aliasID < 0) {
                return nullptr;
            }
            for (auto* alias : a_quest->aliases) {
                if (alias && alias->aliasID == static_cast<std::uint32_t>(a_aliasID) && alias->owningQuest == a_quest) {
                    return alias;
                }
            }
            return nullptr;
        }

        template <Flag F>
        bool aliasHas(std::monostate, RE::TESQuest* a_quest, std::int32_t a_aliasID)
        {
            const auto* alias = findAlias(a_quest, a_aliasID);
            return alias && alias->flags.all(F);
        }

        // The alias this one links to when it uses an external alias (BGSBaseAlias vtable slot 7,
        // the same function in Fallout4VR.exe as in the flat game).
        RE::BGSBaseAlias* linkedAlias(RE::TESQuest* a_quest, std::int32_t a_aliasID)
        {
            auto* alias = findAlias(a_quest, a_aliasID);
            return alias && alias->flags.all(Flag::kExternalLink) ? alias->GetLinkedAlias() : nullptr;
        }
    }

    void bindAliasNatives(VM& a_vm)
    {
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasReservesRef", aliasHas<Flag::kReserves>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasOptional", aliasHas<Flag::kOptional>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasQuestObject", aliasHas<Flag::kQuestObject>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasAllowReuse", aliasHas<Flag::kAllowReuse>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasAllowDead", aliasHas<Flag::kAllowDead>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasFindLoadedOnly", aliasHas<Flag::kLoadedOnly>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasEssential", aliasHas<Flag::kEssential>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasAllowDisabled", aliasHas<Flag::kAllowDisabled>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasStoresName", aliasHas<Flag::kStoreName>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasAllowsReserved", aliasHas<Flag::kAllowReserved>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasProtected", aliasHas<Flag::kProtected>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasForcedFromAlias", aliasHas<Flag::kForcedFromAlias>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasAllowsDestroyed", aliasHas<Flag::kAllowDestroyed>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasFindPlayerClosest", aliasHas<Flag::kFindPlayerClosest>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasUsesStoredName", aliasHas<Flag::kUsesNames>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasInitiallyDisabled", aliasHas<Flag::kInitiallyDisabled>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasAllowsCleared", aliasHas<Flag::kAllowCleared>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasClearsNameOnRemove", aliasHas<Flag::kClearNameOnRemove>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasFindActorsOnly", aliasHas<Flag::kActorsOnly>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasIsTransient", aliasHas<Flag::kTransient>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasUsesExternalLink", aliasHas<Flag::kExternalLink>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasNoPickpocket", aliasHas<Flag::kNoPickPocket>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasIsDataAlias", aliasHas<Flag::kDataAlias>, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasSceneOptional", aliasHas<Flag::kSceneOptional>, kMainThread);

        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasName", +[](std::monostate, RE::TESQuest* a_quest, std::int32_t a_aliasID) -> std::string {
            const auto* alias = findAlias(a_quest, a_aliasID);
            return alias && alias->aliasName.c_str() ? alias->aliasName.c_str() : "";
        }, kMainThread);

        a_vm.BindNativeMethod(kGardenOfEden, "GetLinkedExternalAliasID", +[](std::monostate, RE::TESQuest* a_quest, std::int32_t a_aliasID) {
            const auto* linked = linkedAlias(a_quest, a_aliasID);
            return linked ? toInt(linked->aliasID) : 0;
        }, kMainThread);

        // The external quest's FormID as "0x67ff9" (psc); "" without an external link.
        a_vm.BindNativeMethod(kGardenOfEden, "GetAliasExternalQuestHexFormID", +[](std::monostate, RE::TESQuest* a_quest, std::int32_t a_aliasID) -> std::string {
            auto* alias = findAlias(a_quest, a_aliasID);
            if (!alias || !alias->flags.all(Flag::kExternalLink)) {
                return {};
            }
            const auto* external = alias->QExternalQuest();
            return external ? std::format("0x{:x}", external->GetFormID()) : std::string{};
        }, kMainThread);
    }
}
