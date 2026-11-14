#include "PCH.h"
#include "goe/Bind.h"

// FindActors, ProcessActors, GetNearbyHostiles, HasKeywordInArray and GetSex. The filters follow
// the GardenOfEden.psc documentation, including the parameters added after v8.0 (combat target,
// name, return mode, return order and process level). v8.0's level filter accepted an actor that
// passed either bound; here both bounds apply.
namespace goevr::goe
{
    namespace
    {
        // Fallout4.esm PlayerKeyword: the player is never returned.
        constexpr RE::TESFormID kPlayerKeyword = 0x99306;

        enum class KeywordMode : std::int32_t
        {
            kSkip = -1,
            kAny = 0,
            kAll = 1
        };

        bool hasKeywords(RE::TESObjectREFR* a_ref, const std::vector<RE::BGSKeyword*>& a_keywords, bool a_all)
        {
            if (!a_ref || a_keywords.empty()) {
                return false;
            }
            std::size_t found = 0;
            for (auto* keyword : a_keywords) {
                if (keyword && a_ref->HasKeyword(keyword)) {
                    if (!a_all) {
                        return true;
                    }
                    ++found;
                }
            }
            return a_all && found == a_keywords.size();
        }

        std::int32_t sexOf(RE::Actor* a_actor)
        {
            auto* npc = a_actor ? a_actor->GetNPC() : nullptr;
            if (!npc) {
                return -1;
            }
            const auto sex = std::to_underlying(npc->GetSex());
            return sex == 0 || sex == 1 ? sex : -1;
        }

        // -1 skips a tri-state filter; otherwise 0 asks for false and 1 for true.
        bool passes(std::int32_t a_filter, bool a_value)
        {
            return a_filter < 0 || (a_filter == 1) == a_value;
        }

        std::mt19937& random()
        {
            static std::mt19937 engine{ std::random_device{}() };
            return engine;
        }

        struct Query
        {
            std::vector<RE::BGSKeyword*> mustHave;
            std::vector<RE::BGSKeyword*> exclude;
            std::int32_t mustHaveMode = 1;
            std::int32_t excludeMode = 1;
            RE::TESObjectREFR* origin = nullptr;
            float distance = -1.0F;
            std::int32_t lifeState = -1;
            std::int32_t loadedState = -1;
            std::int32_t hostileState = -1;
            std::int32_t sex = -1;
            std::int32_t minLevel = -1;
            std::int32_t maxLevel = -1;
            RE::Actor* combatTarget = nullptr;
            RE::BGSKeyword* combatTargetKeyword = nullptr;
            std::string name;
            std::int32_t returnMode = 0;
            std::int32_t returnOrder = 1;
        };

        bool matches(const Query& a_query, RE::Actor* a_actor, RE::Actor* a_player, RE::BGSKeyword* a_playerKeyword)
        {
            if (a_playerKeyword && a_actor->HasKeyword(a_playerKeyword)) {
                return false;
            }
            if (a_query.mustHaveMode != std::to_underlying(KeywordMode::kSkip) &&
                !hasKeywords(a_actor, a_query.mustHave, a_query.mustHaveMode == std::to_underlying(KeywordMode::kAll))) {
                return false;
            }
            if (a_query.excludeMode != std::to_underlying(KeywordMode::kSkip) &&
                hasKeywords(a_actor, a_query.exclude, a_query.excludeMode == std::to_underlying(KeywordMode::kAll))) {
                return false;
            }
            if (a_query.sex >= 0 && sexOf(a_actor) != a_query.sex) {
                return false;
            }
            if (a_query.minLevel >= 0 || a_query.maxLevel >= 0) {
                const std::int32_t level = a_actor->GetLevel();
                if ((a_query.minLevel >= 0 && level < a_query.minLevel) || (a_query.maxLevel >= 0 && level > a_query.maxLevel)) {
                    return false;
                }
            }
            if (!passes(a_query.lifeState, !a_actor->IsDead(true)) ||
                !passes(a_query.loadedState, a_actor->GetFullyLoaded3D() != nullptr) ||
                !passes(a_query.hostileState, a_player && a_actor->GetHostileToActor(a_player))) {
                return false;
            }
            if (a_query.origin && a_query.distance >= 0.0F &&
                a_query.origin->data.location.GetDistance(a_actor->data.location) > a_query.distance) {
                return false;
            }
            if (a_query.combatTarget || a_query.combatTargetKeyword) {
                const auto target = a_actor->currentCombatTarget.get();
                if (!target || (a_query.combatTarget && target.get() != a_query.combatTarget) ||
                    (a_query.combatTargetKeyword && !target->HasKeyword(a_query.combatTargetKeyword))) {
                    return false;
                }
            }
            if (!a_query.name.empty()) {
                const char* name = a_actor->GetDisplayFullName();
                if (!name || _stricmp(name, a_query.name.c_str()) != 0) {
                    return false;
                }
            }
            return true;
        }

        // Applies the filters, then the return order and return mode.
        std::vector<RE::Actor*> select(const Query& a_query, const std::vector<RE::Actor*>& a_candidates)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            auto* playerKeyword = RE::TESForm::GetFormByID<RE::BGSKeyword>(kPlayerKeyword);
            std::vector<RE::Actor*> result;
            for (auto* actor : a_candidates) {
                if (actor && std::ranges::find(result, actor) == result.end() && matches(a_query, actor, player, playerKeyword)) {
                    result.push_back(actor);
                }
            }
            if (result.empty()) {
                return result;
            }

            const RE::TESObjectREFR* origin = a_query.origin ? a_query.origin : player;
            const auto distanceTo = [origin](const RE::Actor* a_actor) {
                return origin ? origin->data.location.GetDistance(a_actor->data.location) : 0.0F;
            };
            if (a_query.returnMode == 1) {
                return { *std::ranges::min_element(result, {}, distanceTo) };
            }
            if (a_query.returnMode == 2) {
                std::uniform_int_distribution<std::size_t> pick{ 0, result.size() - 1 };
                return { result[pick(random())] };
            }
            if (a_query.origin) {
                if (a_query.returnOrder == 1) {
                    std::ranges::stable_sort(result, std::less{}, distanceTo);
                } else if (a_query.returnOrder == 2) {
                    std::ranges::stable_sort(result, std::greater{}, distanceTo);
                } else {
                    std::ranges::shuffle(result, random());
                }
            }
            return result;
        }

        // aiSelectiveProcessMode: 0 all, 1 high, 2 low, 3 middle-low, 4 middle-high.
        std::vector<RE::Actor*> processActors(std::int32_t a_processMode)
        {
            std::vector<RE::Actor*> actors;
            auto* lists = RE::ProcessLists::GetSingleton();
            if (!lists) {
                return actors;
            }
            const auto add = [&actors](const RE::BSTArray<RE::ActorHandle>& a_handles) {
                for (const auto& handle : a_handles) {
                    if (const auto actor = handle.get()) {
                        actors.push_back(actor.get());
                    }
                }
            };
            if (a_processMode == 0 || a_processMode == 1) {
                add(lists->highActorHandles);
            }
            if (a_processMode == 0 || a_processMode == 2) {
                add(lists->lowActorHandles);
            }
            if (a_processMode == 0 || a_processMode == 3) {
                add(lists->middleLowActorHandles);
            }
            if (a_processMode == 0 || a_processMode == 4) {
                add(lists->middleHighActorHandles);
            }
            return actors;
        }

        std::vector<RE::Actor*> findActors(std::monostate,
            std::vector<RE::BGSKeyword*> a_mustHave, std::vector<RE::BGSKeyword*> a_exclude,
            std::int32_t a_mustHaveMode, std::int32_t a_excludeMode, RE::TESObjectREFR* a_origin, float a_distance,
            std::int32_t a_lifeState, std::int32_t a_loadedState, std::int32_t a_hostileState, std::int32_t a_sex,
            std::int32_t a_minLevel, std::int32_t a_maxLevel, RE::Actor* a_combatTarget, RE::BGSKeyword* a_combatTargetKeyword,
            std::string a_name, std::int32_t a_returnMode, std::int32_t a_returnOrder, std::int32_t a_processMode)
        {
            const Query query{ std::move(a_mustHave), std::move(a_exclude), a_mustHaveMode, a_excludeMode, a_origin, a_distance,
                a_lifeState, a_loadedState, a_hostileState, a_sex, a_minLevel, a_maxLevel, a_combatTarget, a_combatTargetKeyword,
                std::move(a_name), a_returnMode, a_returnOrder };
            return select(query, processActors(a_processMode));
        }

        std::vector<RE::Actor*> processActorList(std::monostate, std::vector<RE::Actor*> a_actors,
            std::vector<RE::BGSKeyword*> a_mustHave, std::vector<RE::BGSKeyword*> a_exclude,
            std::int32_t a_mustHaveMode, std::int32_t a_excludeMode, RE::TESObjectREFR* a_origin, float a_distance,
            std::int32_t a_lifeState, std::int32_t a_loadedState, std::int32_t a_hostileState, std::int32_t a_sex,
            std::int32_t a_minLevel, std::int32_t a_maxLevel, RE::Actor* a_combatTarget, RE::BGSKeyword* a_combatTargetKeyword,
            std::string a_name, std::int32_t a_returnMode, std::int32_t a_returnOrder)
        {
            const Query query{ std::move(a_mustHave), std::move(a_exclude), a_mustHaveMode, a_excludeMode, a_origin, a_distance,
                a_lifeState, a_loadedState, a_hostileState, a_sex, a_minLevel, a_maxLevel, a_combatTarget, a_combatTargetKeyword,
                std::move(a_name), a_returnMode, a_returnOrder };
            return select(query, a_actors);
        }

        // Living, loaded actors hostile to the player within afDistance of akOrigoRef (the player
        // when None), as v8.0.
        std::vector<RE::Actor*> getNearbyHostiles(std::monostate, RE::TESObjectREFR* a_origin, float a_distance)
        {
            Query query;
            query.mustHaveMode = std::to_underlying(KeywordMode::kSkip);
            query.excludeMode = std::to_underlying(KeywordMode::kSkip);
            query.origin = a_origin ? a_origin : RE::PlayerCharacter::GetSingleton();
            query.distance = a_distance;
            query.lifeState = 1;
            query.loadedState = 1;
            query.hostileState = 1;
            return select(query, processActors(0));
        }
    }

    void bindSearchNatives(VM& a_vm)
    {
        a_vm.BindNativeMethod(kGardenOfEden, "FindActors", findActors, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "ProcessActors", processActorList, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetNearbyHostiles", getNearbyHostiles, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "HasKeywordInArray", +[](std::monostate, RE::TESObjectREFR* a_ref, std::vector<RE::BGSKeyword*> a_keywords, bool a_all) {
            return hasKeywords(a_ref, a_keywords, a_all);
        }, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "GetSex", +[](std::monostate, RE::Actor* a_actor) { return sexOf(a_actor); }, kMainThread);
    }
}
