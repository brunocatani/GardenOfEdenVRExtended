#include "PCH.h"
#include "goe/Bind.h"

// Natives that read plugin-record data from forms. Every form class read here was checked
// against Fallout4VR.exe 1.2.72: its ConcreteFormFactory allocates the size CommonLibF4VR
// asserts (README.md, "Verification"), so the record layouts are the flat game's.
namespace goevr::goe
{
    namespace
    {
        std::string text(const char* a_text)
        {
            return a_text ? a_text : "";
        }

        std::string text(const RE::BGSLocalizedString& a_text)
        {
            return text(a_text.c_str());
        }

        std::string text(const RE::BSFixedString& a_text)
        {
            return text(a_text.c_str());
        }

        // Terminal menu items are found by their CK ID (aiMenuItemID, starting at 1).
        const RE::BGSTerminal::MenuItem* menuItem(const RE::BGSTerminal* a_terminal, std::int32_t a_id)
        {
            if (!a_terminal || a_id <= 0) {
                return nullptr;
            }
            for (const auto& item : a_terminal->menuItems) {
                if (item.id == a_id) {
                    return &item;
                }
            }
            return nullptr;
        }

        // Menu item type (the TERM record's ANAM, kept in MenuItem::flags) decides which member of
        // selectionResult is set. Values from every TERM in Fallout4.esm: 4 carries a submenu
        // terminal (TNAM), 5 and 6 are the other submenu kinds, 8 carries display text (UNAM).
        constexpr std::int8_t kSubmenuTerminal = 4;
        constexpr std::int8_t kDisplayText = 8;

        void bindEffectShader(VM& a_vm)
        {
            using F = RE::TESEffectShader;
            bindField<F>(a_vm, kGardenOfEden, "GetFillAlphaFadeInTime", [](const F& f) { return f.data.fillAlphaFadeInTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillAlphaFullTime", [](const F& f) { return f.data.fillAlphaFullTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillAlphaFadeOutTime", [](const F& f) { return f.data.fillAlphaFadeOutTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillAlphaPersistentPercent", [](const F& f) { return f.data.fillAlphaPersistentPercent; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillAlphaPulseAmplitude", [](const F& f) { return f.data.fillAlphaPulseAmplitude; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillAlphaPulseFrequency", [](const F& f) { return f.data.fillAlphaPulseFrequency; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillTextureUAnimSpeed", [](const F& f) { return f.data.fillTextureUAnimSpeed; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillTextureVAnimSpeed", [](const F& f) { return f.data.fillTextureVAnimSpeed; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeExponentValue", [](const F& f) { return f.data.edgeExponentValue; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeAlphaFadeInTime", [](const F& f) { return f.data.edgeAlphaFadeInTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeAlphaFullTime", [](const F& f) { return f.data.edgeAlphaFullTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeAlphaFadeOutTime", [](const F& f) { return f.data.edgeAlphaFadeOutTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeAlphaPersistentPercent", [](const F& f) { return f.data.edgeAlphaPersistentPercent; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeAlphaPulseAmplitude", [](const F& f) { return f.data.edgeAlphaPulseAmplitude; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeAlphaPulseFrequency", [](const F& f) { return f.data.edgeAlphaPulseFrequency; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillAlphaFullPercent", [](const F& f) { return f.data.fillAlphaFullPercent; });
            bindField<F>(a_vm, kGardenOfEden, "GetEdgeAlphaFullPercent", [](const F& f) { return f.data.edgeAlphaFullPercent; });
            bindField<F>(a_vm, kGardenOfEden, "GetAlphaTestStartTime", [](const F& f) { return f.data.alphaTestStartTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetAlphaTestStartValue", [](const F& f) { return f.data.alphaTestStartValue; });
            // v8.0 bound GetAlphaTestEndTime to the start-time reader; this reads the end time.
            bindField<F>(a_vm, kGardenOfEden, "GetAlphaTestEndTime", [](const F& f) { return f.data.alphaTestEndTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetAlphaTestEndValue", [](const F& f) { return f.data.alphaTestEndValue; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillTextureUScale", [](const F& f) { return f.data.fillTextureUScale; });
            bindField<F>(a_vm, kGardenOfEden, "GetFillTextureVScale", [](const F& f) { return f.data.fillTextureVScale; });
        }

        void bindCameraShot(VM& a_vm)
        {
            using F = RE::BGSCameraShot;
            bindField<F>(a_vm, kGardenOfEden, "GetPlayerTimeMult", [](const F& f) { return f.data.playerTimeMult; });
            bindField<F>(a_vm, kGardenOfEden, "GetTargetTimeMult", [](const F& f) { return f.data.targetTimeMult; });
            bindField<F>(a_vm, kGardenOfEden, "GetGlobalTimeMult", [](const F& f) { return f.data.globalTimeMult; });
            bindField<F>(a_vm, kGardenOfEden, "GetCamShotMaxTime", [](const F& f) { return f.data.maxTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetCamShotMinTime", [](const F& f) { return f.data.minTime; });
            bindField<F>(a_vm, kGardenOfEden, "GetTargetPercentBetweenActors", [](const F& f) { return f.data.targetPercentBetweenActors; });
            bindField<F>(a_vm, kGardenOfEden, "GetNearTargetDistance", [](const F& f) { return f.data.nearTargetDistance; });
            bindField<F>(a_vm, kGardenOfEden, "GetLocationSpring", [](const F& f) { return f.data.locationSpring; });
            bindField<F>(a_vm, kGardenOfEden, "GetTargetSpring", [](const F& f) { return f.data.targetSpring; });
            bindField<F>(a_vm, kGardenOfEden, "GetRotationOffsetX", [](const F& f) { return f.data.rotationOffsetX; });
            bindField<F>(a_vm, kGardenOfEden, "GetRotationOffsetY", [](const F& f) { return f.data.rotationOffsetY; });
            bindField<F>(a_vm, kGardenOfEden, "GetRotationOffsetZ", [](const F& f) { return f.data.rotationOffsetZ; });
        }

        void bindProjectileAndExplosion(VM& a_vm)
        {
            using P = RE::BGSProjectile;
            bindField<P>(a_vm, kGardenOfEden, "GetProjectileLight", [](const P& f) { return f.data.light; });
            bindField<P>(a_vm, kGardenOfEden, "GetMuzzleFlashLight", [](const P& f) { return f.data.muzzleFlashLight; });
            bindField<P>(a_vm, kGardenOfEden, "GetExplosion", [](const P& f) { return f.data.explosionType; });
            bindField<P>(a_vm, kGardenOfEden, "GetVATSProjectile", [](const P& f) { return f.data.vatsProjectile; });
            bindField<P>(a_vm, kGardenOfEden, "GetActiveSoundLoop", [](const P& f) { return f.data.activeSoundLoop; });
            bindField<P>(a_vm, kGardenOfEden, "GetCountdownSound", [](const P& f) { return f.data.countdownSound; });
            bindField<P>(a_vm, kGardenOfEden, "GetDeactivateSound", [](const P& f) { return f.data.deactivateSound; });
            bindField<P>(a_vm, kGardenOfEden, "GetWeaponSource", [](const P& f) { return f.data.defaultWeaponSource; });
            bindField<P>(a_vm, kGardenOfEden, "GetDecalTextureSet", [](const P& f) { return f.data.decalData; });

            using E = RE::BGSExplosion;
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionLight", [](const E& f) { return f.data.light; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionSpawnedProjectile", [](const E& f) { return f.data.spawnProjectile; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionSpreadDegrees", [](const E& f) { return f.data.projectileSpread; });
            a_vm.BindNativeMethod(kGardenOfEden, "GetExplosionProjectileCount", +[](std::monostate, E* a_explosion) {
                return a_explosion ? toInt(a_explosion->data.projectileCount) : -1;
            }, kMainThread);
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionForce", [](const E& f) { return f.data.force; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionDamage", [](const E& f) { return f.data.damage; });
            // v8.0 returned the image-space radius here; the record's inner radius is what the name asks for.
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionInnerRadius", [](const E& f) { return f.data.innerRadius; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionOuterRadius", [](const E& f) { return f.data.outerRadius; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionImageSpaceRadius", [](const E& f) { return f.data.imageSpaceRadius; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionVerticalOffsetMult", [](const E& f) { return f.data.verticalOffsetMult; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionPlacedObjectAutoFadeDelay", [](const E& f) { return f.data.placedObjectFadeDelay; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionSound1", [](const E& f) { return f.data.sound1; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionSound2", [](const E& f) { return f.data.sound2; });
            bindField<E>(a_vm, kGardenOfEden, "GetExplosionImpactDataSet", [](const E& f) { return f.data.impactDataSet; });
        }

        void bindLightAndHazard(VM& a_vm)
        {
            using L = RE::TESObjectLIGH;
            bindField<L>(a_vm, kGardenOfEden, "GetLightFallOffExponent", [](const L& f) { return f.data.fallOffExponent; });
            bindField<L>(a_vm, kGardenOfEden, "GetLightFOV", [](const L& f) { return f.data.fov; });
            bindField<L>(a_vm, kGardenOfEden, "GetNearClipDistance", [](const L& f) { return f.data.nearDistance; });
            bindField<L>(a_vm, kGardenOfEden, "GetFlickerPeriod", [](const L& f) { return f.data.flickerPeriodRecip; });
            bindField<L>(a_vm, kGardenOfEden, "GetFlickerIntensityAmplitude", [](const L& f) { return f.data.flickerIntensityAmplitude; });
            bindField<L>(a_vm, kGardenOfEden, "GetFlickerMovementAmplitude", [](const L& f) { return f.data.flickerMovementAmplitude; });
            bindField<L>(a_vm, kGardenOfEden, "GetAttentuationConstant", [](const L& f) { return f.data.attenConstant; });
            bindField<L>(a_vm, kGardenOfEden, "GetAttentuationScalar", [](const L& f) { return f.data.attenScalar; });
            bindField<L>(a_vm, kGardenOfEden, "GetAttentuationExponent", [](const L& f) { return f.data.attenExponent; });
            bindField<L>(a_vm, kGardenOfEden, "GetGodraysNearClipDistance", [](const L& f) { return f.data.godrayNearClipDistance; });
            bindField<L>(a_vm, kGardenOfEden, "GetLightNearDistance", [](const L& f) { return f.data.nearDistance; });

            using H = RE::BGSHazard;
            bindField<H>(a_vm, kGardenOfEden, "GetHazardRadius", [](const H& f) { return f.data.radius; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardLifetime", [](const H& f) { return f.data.lifetime; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardImageSpaceRadius", [](const H& f) { return f.data.imageSpaceRadius; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardTargetInterval", [](const H& f) { return f.data.targetInterval; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardLight", [](const H& f) { return f.data.light; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardImpactDataSet", [](const H& f) { return f.data.impactDataSet; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardSound", [](const H& f) { return f.data.sound; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardFullEffectRadius", [](const H& f) { return f.data.fullEffectRadius; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardTaperWeight", [](const H& f) { return f.data.taperWeight; });
            bindField<H>(a_vm, kGardenOfEden, "GetHazardTaperCurve", [](const H& f) { return f.data.taperCurve; });
        }

        void bindObjects(VM& a_vm)
        {
            using D = RE::TESObjectDOOR;
            bindField<D>(a_vm, kGardenOfEden, "GetDoorOpenSound", [](const D& f) { return f.openSound; });
            bindField<D>(a_vm, kGardenOfEden, "GetDoorCloseSound", [](const D& f) { return f.closeSound; });
            bindField<D>(a_vm, kGardenOfEden, "GetDoorLoopSound", [](const D& f) { return f.loopSound; });
            bindField<D>(a_vm, kGardenOfEden, "GetAltOpenText", [](const D& f) { return text(f.altOpenText); });
            bindField<D>(a_vm, kGardenOfEden, "GetAltCloseText", [](const D& f) { return text(f.altCloseText); });

            using A = RE::TESObjectACTI;
            bindField<A>(a_vm, kGardenOfEden, "GetActivatorLoopSound", [](const A& f) { return f.soundLoop; });
            bindField<A>(a_vm, kGardenOfEden, "GetActivatorActivateSound", [](const A& f) { return f.soundActivate; });
            bindField<A>(a_vm, kGardenOfEden, "GetWaterType", [](const A& f) { return f.waterForm; });

            using C = RE::TESObjectCONT;
            bindField<C>(a_vm, kGardenOfEden, "GetContainerOpenSound", [](const C& f) { return f.openSound; });
            bindField<C>(a_vm, kGardenOfEden, "GetContainerCloseSound", [](const C& f) { return f.closeSound; });
            bindField<C>(a_vm, kGardenOfEden, "GetContainerTakeAllSound", [](const C& f) { return f.takeAllSound; });
            bindField<C>(a_vm, kGardenOfEden, "GetContainOnlyList", [](const C& f) { return f.containsOnlyList; });

            bindField<RE::BGSTalkingActivator>(a_vm, kGardenOfEden, "GetTalkingActivatorVoiceType", [](const RE::BGSTalkingActivator& f) { return f.voiceType; });
            bindField<RE::TESObjectBOOK>(a_vm, kGardenOfEden, "GetBookInventoryArt", [](const RE::TESObjectBOOK& f) { return f.inventoryModel; });
            bindField<RE::TESObjectSTAT>(a_vm, kGardenOfEden, "GetStaticLeafAmplitude", [](const RE::TESObjectSTAT& f) { return f.data.leafAmplitude; });
            bindField<RE::TESObjectSTAT>(a_vm, kGardenOfEden, "GetStaticLeafFrequency", [](const RE::TESObjectSTAT& f) { return f.data.leafFrequency; });
            bindField<RE::BGSMovableStatic>(a_vm, kGardenOfEden, "GetLoopingSound", [](const RE::BGSMovableStatic& f) { return f.soundLoop; });
            bindField<RE::BGSIdleMarker>(a_vm, kGardenOfEden, "GetAnimArchType", [](const RE::BGSIdleMarker& f) { return f.animArchType; });
            bindField<RE::BGSIdleMarker>(a_vm, kGardenOfEden, "GetFlavorAnim", [](const RE::BGSIdleMarker& f) { return f.flavorAnim; });
            bindField<RE::BGSNote>(a_vm, kGardenOfEden, "GetProgramFile", [](const RE::BGSNote& f) { return text(f.programFile); });
            bindField<RE::TESAmmo>(a_vm, kGardenOfEden, "GetAmmoShortName", [](const RE::TESAmmo& f) { return text(f.shortDesc); });

            using U = RE::TESFurniture;
            bindField<U>(a_vm, kGardenOfEden, "GetAssociatedForm", [](const U& f) { return f.associatedForm; });
            bindField<U>(a_vm, kGardenOfEden, "NumFurnitureMarkers", [](const U& f) { return toInt(f.markersArray.size()); });
            a_vm.BindNativeMethod(kGardenOfEden, "GetFurnitureMarkerKeyword", +[](std::monostate, U* a_furniture, std::int32_t a_index) -> RE::BGSKeyword* {
                if (!a_furniture || a_index < 0 || static_cast<std::uint32_t>(a_index) >= a_furniture->markersArray.size()) {
                    return nullptr;
                }
                return a_furniture->markersArray[a_index].actorMustHaveKeyword;
            }, kMainThread);
        }

        void bindActorBase(VM& a_vm)
        {
            using N = RE::TESNPC;
            bindField<N>(a_vm, kGardenOfEden, "GetForcedLocRefType", [](const N& f) { return f.forcedType; });
            bindField<N>(a_vm, kGardenOfEden, "GetFarAwaySkin", [](const N& f) { return f.farSkin; });
            bindField<N>(a_vm, kGardenOfEden, "GetFaceTemplateActorBase", [](const N& f) { return f.faceNPC; });
            bindField<N>(a_vm, kGardenOfEden, "GetGiftFilter", [](const N& f) { return f.giftFilter; });
            bindField<N>(a_vm, kGardenOfEden, "GetPowerArmorFurniture", [](const N& f) { return f.powerArmorFurn; });
            bindField<N>(a_vm, kGardenOfEden, "GetShortName", [](const N& f) { return text(f.shortName); });
            // SetShortName(ActorBase, String) -> String: the new short name ("" when nothing was set).
            a_vm.BindNativeMethod(kGardenOfEden, "SetShortName", +[](std::monostate, N* a_npc, std::string a_name) -> std::string {
                if (!a_npc || a_name.empty()) {
                    return {};
                }
                a_npc->shortName = a_name;
                return text(a_npc->shortName);
            }, kMainThread);

            bindField<RE::TESRace>(a_vm, kGardenOfEden, "GetRaceSizeType", [](const RE::TESRace& f) {
                // Small = 1, Medium = 2, Large = 3, ExtraLarge = 4 (psc); RACE_SIZE counts from 0.
                return toInt(std::to_underlying(f.data.raceSize.get())) + 1;
            });
        }

        void bindWorldData(VM& a_vm)
        {
            using Z = RE::BGSEncounterZone;
            bindField<Z>(a_vm, kGardenOfEden, "GetEncounterZoneOwner", [](const Z& f) { return f.data.zoneOwner; });
            bindField<Z>(a_vm, kGardenOfEden, "GetMatchPCBelowMin", [](const Z& f) { return f.data.flags.all(RE::ENCOUNTER_ZONE_DATA::FLAG::kMatchPCBelowMin); });
            bindField<Z>(a_vm, kGardenOfEden, "GetDisableCombatBoundary", [](const Z& f) { return f.data.flags.all(RE::ENCOUNTER_ZONE_DATA::FLAG::kDisableCombatBoundary); });

            using L = RE::BGSLocation;
            bindField<L>(a_vm, kGardenOfEden, "GetMusicType", [](const L& f) { return f.musicType; });
            bindField<L>(a_vm, kGardenOfEden, "GetWorldLocRadius", [](const L& f) { return f.worldLocRadius; });
            bindField<L>(a_vm, kGardenOfEden, "GetActorFadeMult", [](const L& f) { return f.actorFadeMult; });

            bindField<RE::TESObjectCELL>(a_vm, kGardenOfEden, "GetCellWorldSpace", [](const RE::TESObjectCELL& f) { return f.worldSpace; });
            bindField<RE::TESImageSpaceModifier>(a_vm, kGardenOfEden, "GetUseTargetForRadialBlur", [](const RE::TESImageSpaceModifier& f) { return static_cast<bool>(f.data.useTargetForRadialBlur); });
            bindField<RE::TESImageSpaceModifier>(a_vm, kGardenOfEden, "GetUseTargetForDepthOfField", [](const RE::TESImageSpaceModifier& f) { return static_cast<bool>(f.data.useTargetForDepthOfField); });
        }

        void bindMiscForms(VM& a_vm)
        {
            bindField<RE::BGSMessage>(a_vm, kGardenOfEden, "GetMessageSWFFile", [](const RE::BGSMessage& f) { return text(f.swfFile); });
            bindField<RE::BGSMessage>(a_vm, kGardenOfEden, "GetMessageShortTitle", [](const RE::BGSMessage& f) { return text(f.shortName); });
            bindField<RE::BGSPerk>(a_vm, kGardenOfEden, "GetPerkSound", [](const RE::BGSPerk& f) { return f.sound; });
            bindField<RE::BGSSoundCategory>(a_vm, kGardenOfEden, "GetParentSoundCategory", [](const RE::BGSSoundCategory& f) { return f.parentCategory; });
            bindField<RE::BGSSoundCategory>(a_vm, kGardenOfEden, "GetSliderSoundCategory", [](const RE::BGSSoundCategory& f) { return f.sliderCategory; });
            bindField<RE::TESTopicInfo>(a_vm, kGardenOfEden, "GetTopicInfoResetGlobal", [](const RE::TESTopicInfo& f) { return f.resetGlobal; });

            using I = RE::TESIdleForm;
            bindField<I>(a_vm, kGardenOfEden, "GetBehaviorGraphName", [](const I& f) { return text(f.behaviorGraphName); });
            bindField<I>(a_vm, kGardenOfEden, "GetAnimEventName", [](const I& f) { return text(f.animEventName); });
            // v8.0 bound GetAnimFileName to the event-name reader; this reads the file name.
            bindField<I>(a_vm, kGardenOfEden, "GetAnimFileName", [](const I& f) { return text(f.animFileName); });

            bindField<RE::BGSScene>(a_vm, kGardenOfEden, "GetSceneTemplate", [](const RE::BGSScene& f) { return f.templateScene; });
            a_vm.BindNativeMethod(kGardenOfEden, "IsScenePhaseRunning", +[](std::monostate, RE::BGSScene* a_scene, std::int32_t a_phase) {
                if (!a_scene || a_phase < 0 || static_cast<std::uint32_t>(a_phase) >= a_scene->phases.size()) {
                    return false;
                }
                const auto* phase = a_scene->phases[a_phase];
                return phase && phase->active;
            }, kMainThread);

            a_vm.BindNativeMethod(kGardenOfEden, "GetOutfitForms", +[](std::monostate, RE::BGSOutfit* a_outfit) {
                std::vector<RE::TESForm*> forms;
                if (a_outfit) {
                    forms.assign(a_outfit->outfitItems.begin(), a_outfit->outfitItems.end());
                }
                return forms;
            }, kMainThread);

            a_vm.BindNativeMethod(kGardenOfEden, "ReturnFormListAsArray", +[](std::monostate, RE::BGSListForm* a_list) {
                std::vector<RE::TESForm*> forms;
                if (a_list) {
                    forms.assign(a_list->arrayOfForms.begin(), a_list->arrayOfForms.end());
                }
                return forms;
            }, kMainThread);
            bindField<RE::BGSListForm>(a_vm, kGardenOfEden, "NumScriptAddedForms", [](const RE::BGSListForm& f) { return toInt(f.scriptAddedFormCount); });

            using F = RE::TESFaction;
            bindField<F>(a_vm, kGardenOfEden, "GetFactionStartHour", [](const F& f) { return toInt(f.vendorData.vendorValues.startHour); });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionEndHour", [](const F& f) { return toInt(f.vendorData.vendorValues.endHour); });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionLocationRadius", [](const F& f) { return toInt(f.vendorData.vendorValues.locationRadius); });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionBuysStolen", [](const F& f) { return static_cast<bool>(f.vendorData.vendorValues.buysStolen); });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionNotBuySell", [](const F& f) { return static_cast<bool>(f.vendorData.vendorValues.notBuySell); });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionBuysNonStolen", [](const F& f) { return static_cast<bool>(f.vendorData.vendorValues.buysNonStolen); });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionSellBuyList", [](const F& f) { return f.vendorData.vendorSellBuyList; });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionMerchantContainer", [](const F& f) { return f.vendorData.merchantContainer; });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionCrimeArrest", [](const F& f) { return static_cast<bool>(f.crimeData.crimevalues.arrest); });
            bindField<F>(a_vm, kGardenOfEden, "GetFactionCrimeAttackOnSight", [](const F& f) { return static_cast<bool>(f.crimeData.crimevalues.attackOnSight); });
        }

        void bindQuestAndPackage(VM& a_vm)
        {
            using Q = RE::TESQuest;
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestCompleteXPGlobal", [](const Q& f) { return f.questCompleteXPGlobal; });
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestEventID", [](const Q& f) { return toInt(f.eventID); });
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestSWFFile", [](const Q& f) { return text(f.swfFile); });
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestTotalRefsAliased", [](const Q& f) { return toInt(f.totalRefsAliased); });
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestCurrentStage", [](const Q& f) { return toInt(f.currentStage); });
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestAlreadyRun", [](const Q& f) { return static_cast<bool>(f.alreadyRun); });
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestPriority", [](const Q& f) { return toInt(f.data.priority); });
            bindField<Q>(a_vm, kGardenOfEden, "GetQuestType", [](const Q& f) { return toInt(f.data.questType); });
            a_vm.BindNativeMethod(kGardenOfEden, "GetQuestScenes", +[](std::monostate, Q* a_quest) {
                std::vector<RE::BGSScene*> scenes;
                if (a_quest) {
                    scenes.assign(a_quest->scenes.begin(), a_quest->scenes.end());
                }
                return scenes;
            }, kMainThread);

            using P = RE::TESPackage;
            bindField<P>(a_vm, kGardenOfEden, "GetPackageCombatStyle", [](const P& f) { return f.combatStyle; });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageActorCount", [](const P& f) { return toInt(f.refCount); });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageScheduleDataDate", [](const P& f) { return toInt(f.packSched.psData.date); });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageScheduleDataMonth", [](const P& f) { return toInt(f.packSched.psData.month); });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageScheduleDataDayOfWeek", [](const P& f) { return toInt(f.packSched.psData.dayOfWeek); });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageScheduleDataHour", [](const P& f) { return toInt(f.packSched.psData.hour); });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageScheduleDataMin", [](const P& f) { return toInt(f.packSched.psData.min); });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageScheduleDataDuration", [](const P& f) { return toInt(f.packSched.psData.duration); });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageEventDataOnBeginIdle", [](const P& f) { return f.onBegin.idle; });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageEventDataOnChangeIdle", [](const P& f) { return f.onChange.idle; });
            bindField<P>(a_vm, kGardenOfEden, "GetPackageEventDataOnEndIdle", [](const P& f) { return f.onEnd.idle; });
            // IsPackageActorAtTargetRef(Package, Actor, int abOtherRadius = 0): TESPackage vtable slot
            // 0x4C, the same function in Fallout4VR.exe as in the flat game.
            a_vm.BindNativeMethod(kGardenOfEden, "IsPackageActorAtTargetRef", +[](std::monostate, P* a_package, RE::Actor* a_actor, std::int32_t a_radius) {
                return a_package && a_actor && a_package->IsActorAtRefTarget(a_actor, a_radius);
            }, kMainThread);
        }

        // Terminal natives moved to GardenOfEden2 after v8.0 and take the menu item's CK ID.
        void bindTerminal(VM& a_vm)
        {
            using T = RE::BGSTerminal;
            bindField<T>(a_vm, kGardenOfEden2, "GetHeaderText", [](const T& f) { return text(f.headerTextOverride); });
            bindField<T>(a_vm, kGardenOfEden2, "GetWelcomeText", [](const T& f) { return text(f.welcomeText); });
            a_vm.BindNativeMethod(kGardenOfEden2, "GetNthBodyText", +[](std::monostate, T* a_terminal, std::int32_t a_index) -> std::string {
                // aiBodyTextIndex starts at 1, like the CK.
                if (!a_terminal || a_index < 1 || static_cast<std::uint32_t>(a_index) > a_terminal->bodyTextItems.size()) {
                    return {};
                }
                return text(a_terminal->bodyTextItems[a_index - 1].itemText);
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden2, "GetNthMenuItemItemText", +[](std::monostate, T* a_terminal, std::int32_t a_id) -> std::string {
                const auto* item = menuItem(a_terminal, a_id);
                return item ? text(item->itemText) : std::string{};
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden2, "GetNthMenuItemResponseText", +[](std::monostate, T* a_terminal, std::int32_t a_id) -> std::string {
                const auto* item = menuItem(a_terminal, a_id);
                return item ? text(item->responseText) : std::string{};
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden2, "GetNthMenuItemDisplayText", +[](std::monostate, T* a_terminal, std::int32_t a_id) -> std::string {
                const auto* item = menuItem(a_terminal, a_id);
                if (!item || item->flags != kDisplayText || !item->selectionResult.displayText) {
                    return {};
                }
                return text(*item->selectionResult.displayText);
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden2, "GetNthMenuItemSubmenu", +[](std::monostate, T* a_terminal, std::int32_t a_id) -> T* {
                const auto* item = menuItem(a_terminal, a_id);
                return item && item->flags == kSubmenuTerminal ? item->selectionResult.subMenu : nullptr;
            }, kMainThread);
        }

        void bindFormChecks(VM& a_vm)
        {
            a_vm.BindNativeMethod(kGardenOfEden, "IsInitialized", +[](std::monostate, RE::TESForm* a_form) {
                return a_form && a_form->IsInitialized();
            }, kMainThread);
            // IsPlayer(Form): the form is the player's actor base (0x7).
            a_vm.BindNativeMethod(kGardenOfEden, "IsPlayer", +[](std::monostate, RE::TESForm* a_form) {
                return a_form && a_form->GetFormID() == 0x7;
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "IsHeadtrackMarker", +[](std::monostate, RE::TESForm* a_form) {
                return a_form && a_form->IsHeadtrackMarker();
            }, kMainThread);
            a_vm.BindNativeMethod(kGardenOfEden, "IsHeadingMarker", +[](std::monostate, RE::TESForm* a_form) {
                return a_form && a_form->IsHeadingMarker();
            }, kMainThread);
        }
    }

    void bindFormNatives(VM& a_vm)
    {
        bindEffectShader(a_vm);
        bindCameraShot(a_vm);
        bindProjectileAndExplosion(a_vm);
        bindLightAndHazard(a_vm);
        bindObjects(a_vm);
        bindActorBase(a_vm);
        bindWorldData(a_vm);
        bindMiscForms(a_vm);
        bindQuestAndPackage(a_vm);
        bindTerminal(a_vm);
        bindFormChecks(a_vm);
    }
}
