#include "PCH.h"
#include "goe/Bind.h"

// ObjectReference and Actor natives. Engine functions are reached through TESObjectREFR,
// Actor and TESPackage vtable slots whose Fallout4VR.exe 1.2.72 targets match the flat game's
// code (Actor slots are three higher in VR from 0xD1 on; CommonLibF4VR declares the VR-only
// virtuals). AIProcess and MiddleHighProcessData use CommonLibF4VR's VR layouts.
namespace goevr::goe
{
    namespace
    {
        RE::MiddleHighProcessData* middleHigh(RE::Actor* a_actor)
        {
            return a_actor && a_actor->currentProcess ? a_actor->currentProcess->middleHigh : nullptr;
        }

        // The equipped weapon's runtime data, under the lock the engine holds for equippedItems.
        template <class Visit>
        auto withEquippedWeapon(RE::Actor* a_actor, Visit a_visit)
        {
            auto* process = middleHigh(a_actor);
            using Result = std::invoke_result_t<Visit, RE::EquippedItem&, RE::EquippedWeaponData&>;
            if (!process) {
                return Result{};
            }
            RE::BSAutoLock<RE::BSSpinLock> lock{ process->equippedItemsLock };
            for (auto& item : process->equippedItems) {
                auto* object = item.item.object;
                if (!object || object->GetFormType() != RE::ENUM_FORM_ID::kWEAP || !item.data) {
                    continue;
                }
                return a_visit(item, static_cast<RE::EquippedWeaponData&>(*item.data));
            }
            return Result{};
        }

        // Actor::ReloadWeapon, Actor vtable slot 0xF0 in Fallout4VR.exe 1.2.72 (flat 0xEF; same code).
        // It takes the equip index as a 32-bit value in R8D. CommonLib's BGSEquipIndex has a
        // user-declared destructor, so calling through its declaration would pass a pointer there.
        constexpr std::size_t kReloadWeaponSlot = 0xF0;
        using ReloadWeapon_t = bool (*)(RE::Actor*, const RE::BGSObjectInstanceT<RE::TESObjectWEAP>*, std::uint32_t);

        RE::TESObjectREFR* refFromHandle(const RE::ObjectRefHandle& a_handle)
        {
            return a_handle.get().get();
        }

        void bindReferenceFunctions(VM& a_vm)
        {
            a_vm.BindNativeMethod(kGardenOfEden, "IsTalking", +[](std::monostate, RE::TESObjectREFR* a_ref) { return a_ref && a_ref->IsTalking(); }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "IsFloating", +[](std::monostate, RE::TESObjectREFR* a_ref) { return a_ref && a_ref->DoesFloat(); }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "StopCurrentDialogue", +[](std::monostate, RE::TESObjectREFR* a_ref, bool a_force) {
                if (a_ref) {
                    a_ref->StopCurrentDialogue(a_force);
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "PauseCurrentDialogue", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                if (a_ref) {
                    a_ref->PauseCurrentDialogue();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "ResumeCurrentDialogue", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                if (a_ref) {
                    a_ref->ResumeCurrentDialogue();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetActorWidthOrRefDiameter", +[](std::monostate, RE::TESObjectREFR* a_ref) { return a_ref ? a_ref->GetActorWidthOrRefDiameter() : 0.0F; }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetActorHeightOrRefBound", +[](std::monostate, RE::TESObjectREFR* a_ref) { return a_ref ? a_ref->GetActorHeightOrRefBound() : 0.0F; }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "UpdateReferenceLight", +[](std::monostate, RE::TESObjectREFR* a_ref, float a_delta) {
                if (a_ref) {
                    a_ref->UpdateRefLight(a_delta);
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "RemoveAllObjectsWorn", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                if (a_ref) {
                    a_ref->RemoveAllObjectsWorn();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "ClampToGround", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                if (a_ref) {
                    a_ref->ClampToGround();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "InitHavok", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                if (a_ref) {
                    a_ref->InitHavok();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "DestroyInventoryList", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                if (a_ref) {
                    a_ref->DestroyInventoryList();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "ResetInventory", +[](std::monostate, RE::TESObjectREFR* a_ref, bool a_leveledOnly) {
                if (a_ref) {
                    a_ref->ResetInventory(a_leveledOnly);
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "IsPlayerRef", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                return a_ref && a_ref == RE::PlayerCharacter::GetSingleton();
            }, kMainThread);
            // The highest aiItemIndex in the inventory (psc). Item indexes start at 1 and number
            // every item stack of every inventory entry, so this is the stack count; 0 without an
            // inventory.
            a_vm.BindNativeMethod(kGardenOfEden, "GetInventoryItemCount", +[](std::monostate, RE::TESObjectREFR* a_ref) {
                auto* list = a_ref ? a_ref->inventoryList : nullptr;
                if (!list) {
                    return 0;
                }
                RE::BSAutoReadLock lock{ list->rwLock };
                std::int32_t stacks = 0;
                for (const auto& item : list->data) {
                    for (auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
                        ++stacks;
                    }
                }
                return stacks;
            }, kMainThread);
        }

        void bindActorFunctions(VM& a_vm)
        {
            a_vm.BindNativeMethod(kGardenOfEden, "GetCurrentEyeLevel", +[](std::monostate, RE::Actor* a_actor) { return a_actor ? a_actor->GetCurrentEyeLevel() : 0.0F; }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "PickUpObject", +[](std::monostate, RE::Actor* a_actor, RE::TESObjectREFR* a_object, std::int32_t a_count, bool a_playSound) {
                if (a_actor && a_object && a_count > 0) {
                    a_actor->PickUpObject(a_object, a_count, a_playSound);
                }
            }, kMainThread);
            // As v8.0: a temporary package that may start from furniture.
            a_vm.BindNativeMethod(kGardenOfEden, "PutCreatedPackage", +[](std::monostate, RE::Actor* a_actor, RE::TESPackage* a_package) {
                if (a_actor && a_package) {
                    a_actor->PutCreatedPackage(a_package, true, false, true);
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "UpdateAlpha", +[](std::monostate, RE::Actor* a_actor) {
                if (a_actor) {
                    a_actor->UpdateAlpha();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetSpeakingAnimArchetype", +[](std::monostate, RE::Actor* a_actor) { return a_actor ? a_actor->GetSpeakingAnimArchType() : nullptr; }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "DrinkPotion", +[](std::monostate, RE::Actor* a_actor, RE::AlchemyItem* a_potion) {
                if (a_actor && a_potion) {
                    a_actor->DrinkPotion(a_potion, 1);
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "ResetHavokPhysics", +[](std::monostate, RE::Actor* a_actor) {
                if (a_actor) {
                    a_actor->ResetHavokPhysics();
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetWeaponMagicDrawn", +[](std::monostate, RE::Actor* a_actor) { return a_actor && a_actor->GetWeaponMagicDrawn(); }, kMainThread);
            // Sheathed 0, WantToDraw 1, Drawing 2, Drawn 3, WantToSheathe 4, Sheathing 5; -1 without an actor.
            a_vm.BindNativeMethod(kGardenOfEden, "GetWeaponState", +[](std::monostate, RE::Actor* a_actor) -> std::int32_t {
                if (!a_actor) {
                    return -1;
                }
                switch (a_actor->weaponState) {
                case RE::WEAPON_STATE::kSheathed: return 0;
                case RE::WEAPON_STATE::kWantToDraw: return 1;
                case RE::WEAPON_STATE::kDrawing: return 2;
                case RE::WEAPON_STATE::kDrawn: return 3;
                case RE::WEAPON_STATE::kWantToSheathe: return 4;
                case RE::WEAPON_STATE::kSheathing: return 5;
                default: return -1;
                }
            }, kMainThread);
        }

        void bindActorData(VM& a_vm)
        {
            using A = RE::Actor;
            bindField<A>(a_vm, kGardenOfEden, "GetUnderwaterTimer", [](const A& a) { return a.underWaterTimer; });
            bindField<A>(a_vm, kGardenOfEden, "GetEditorLocationForm", [](const A& a) { return a.editorLocForm; });
            bindField<A>(a_vm, kGardenOfEden, "GetEquippedWeight", [](const A& a) { return a.equippedWeight; });
            bindField<A>(a_vm, kGardenOfEden, "GetMyEditorLocation", [](const A& a) { return a.editorLocation; });
            a_vm.BindNativeMethod(kGardenOfEden, "GetMyKiller", +[](std::monostate, A* a_actor) -> A* {
                return a_actor ? a_actor->myKiller.get().get() : nullptr;
            }, kMainThread);
            // SetMyEditorLocation(Actor, Location) -> Location: the location now set.
            a_vm.BindNativeMethod(kGardenOfEden, "SetMyEditorLocation", +[](std::monostate, A* a_actor, RE::BGSLocation* a_location) -> RE::BGSLocation* {
                if (!a_actor || !a_location) {
                    return nullptr;
                }
                a_actor->editorLocation = a_location;
                return a_actor->editorLocation;
            }, kMainThread);
        }

        void bindProcessData(VM& a_vm)
        {
            a_vm.BindNativeMethod(kGardenOfEden, "GetAITargetRef", +[](std::monostate, RE::Actor* a_actor) -> RE::TESObjectREFR* {
                return a_actor && a_actor->currentProcess ? refFromHandle(a_actor->currentProcess->target) : nullptr;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetAIFollowTargetRef", +[](std::monostate, RE::Actor* a_actor) -> RE::TESObjectREFR* {
                return a_actor && a_actor->currentProcess ? refFromHandle(a_actor->currentProcess->followTarget) : nullptr;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetCurrentPackageTarget", +[](std::monostate, RE::Actor* a_actor) -> RE::TESObjectREFR* {
                return a_actor && a_actor->currentProcess ? refFromHandle(a_actor->currentProcess->currentPackage.target) : nullptr;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "ResetCurrentPackageData", +[](std::monostate, RE::Actor* a_actor) {
                auto* process = a_actor ? a_actor->currentProcess : nullptr;
                if (process && process->currentPackage.data && process->currentPackage.package) {
                    process->currentPackage.data->ResetPackData(process->currentPackage.package);
                }
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetCurrentPackageHourEvaluated", +[](std::monostate, RE::Actor* a_actor) -> std::int32_t {
                auto* process = a_actor ? a_actor->currentProcess : nullptr;
                return process && process->middleLow ? process->middleLow->hourPackageEvaluated : -1;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetActorAnimationSpeed", +[](std::monostate, RE::Actor* a_actor) {
                auto* process = middleHigh(a_actor);
                return process ? process->animationSpeed : 0.0F;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetOccupiedFurnitureRef", +[](std::monostate, RE::Actor* a_actor) -> RE::TESObjectREFR* {
                auto* process = middleHigh(a_actor);
                return process ? refFromHandle(process->occupiedFurniture) : nullptr;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetOccupiedFurnitureRefMarkerID", +[](std::monostate, RE::Actor* a_actor) {
                auto* process = middleHigh(a_actor);
                return process ? toInt(process->occupiedFurnitureMarkerID) : 0;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "GetCurrentFurnitureIdle", +[](std::monostate, RE::Actor* a_actor) -> RE::TESIdleForm* {
                auto* process = middleHigh(a_actor);
                return process ? const_cast<RE::TESIdleForm*>(process->furnitureIdle) : nullptr;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "IsAvoidingPlayer", +[](std::monostate, RE::Actor* a_actor) {
                auto* process = middleHigh(a_actor);
                return process && process->avoidPlayer;
            }, kMainThread);
        }

        void bindWeapon(VM& a_vm)
        {
            a_vm.BindNativeMethod(kGardenOfEden, "GetEquippedWeaponAmmo", +[](std::monostate, RE::Actor* a_actor) {
                return withEquippedWeapon(a_actor, [](RE::EquippedItem&, RE::EquippedWeaponData& a_data) { return a_data.ammo; });
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "SetEquippedWeaponLoadedAmmoCount", +[](std::monostate, RE::Actor* a_actor, std::int32_t a_count) {
                if (a_count < 0) {
                    return;
                }
                withEquippedWeapon(a_actor, [a_count](RE::EquippedItem&, RE::EquippedWeaponData& a_data) {
                    a_data.ammoCount = static_cast<std::uint32_t>(a_count);
                    return true;
                });
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "ReloadWeaponSilent", +[](std::monostate, RE::Actor* a_actor) {
                if (!a_actor) {
                    return;
                }
                // Copy the weapon out of the locked list: ReloadWeapon takes the lock itself.
                struct Weapon
                {
                    RE::BGSObjectInstanceT<RE::TESObjectWEAP> instance{ nullptr, nullptr };
                    std::uint32_t equipIndex = 0;
                    bool found = false;
                };
                const auto weapon = withEquippedWeapon(a_actor, [](RE::EquippedItem& a_item, RE::EquippedWeaponData&) {
                    return Weapon{ { static_cast<RE::TESObjectWEAP*>(a_item.item.object), a_item.item.instanceData.get() }, a_item.equipIndex.index, true };
                });
                if (!weapon.found) {
                    return;
                }
                const auto* vtable = *reinterpret_cast<void* const* const*>(a_actor);
                reinterpret_cast<ReloadWeapon_t>(vtable[kReloadWeaponSlot])(a_actor, &weapon.instance, weapon.equipIndex);
            }, kMainThread);
        }

        // MagicEffects of the actor's active effects. The engine bumps ActiveEffectList::iterating
        // around every walk of the list (0xCB2BF0 does), which keeps effects from being removed
        // from it meanwhile; this walk does the same.
        void bindMagicEffects(VM& a_vm)
        {
            a_vm.BindNativeMethod(kGardenOfEden, "GetMagicEffects", +[](std::monostate, RE::Actor* a_actor) {
                std::vector<RE::EffectSetting*> effects;
                auto* list = a_actor ? a_actor->GetActiveEffectList() : nullptr;
                if (!list) {
                    return effects;
                }
                ++list->iterating;
                for (const auto& active : list->data) {
                    const auto* item = active ? active->effect : nullptr;
                    if (item && item->effectSetting) {
                        effects.push_back(item->effectSetting);
                    }
                }
                --list->iterating;
                return effects;
            }, kMainThread);
        }
    }

    void bindReferenceNatives(VM& a_vm)
    {
        bindReferenceFunctions(a_vm);
        bindActorFunctions(a_vm);
        bindActorData(a_vm);
        bindProcessData(a_vm);
        bindWeapon(a_vm);
        bindMagicEffects(a_vm);
    }
}
