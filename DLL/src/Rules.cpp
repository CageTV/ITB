/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Rules.h"

#include <algorithm>
#include <set>

#include <nlohmann/json.hpp>

#ifdef AddForm
#	undef AddForm  // winspool.h macro
#endif

// rules.json:
//   package_list_by_race : [ { "race": "Plugin|ID", "list": "Plugin|ID", "_name": "..." } ]
//       every non-unique, non-templated NPC of the race that has no schedule list from the list's own plugin gets the list
//   ai_by_race           : [ { "race": "Plugin|ID", "aggression": n, "confidence": n, "assistance": n, "aggroRadius": bool } ]
//       prey that flees instead of fighting (applied to non-unique NPCs of the race)
//   attack_caps          : [ { "race": "Plugin|ID", "_name": "...", "caps": { "<attack event>": [stagger, knockdown] } } ]
//       no attack of the race staggers or knocks down more than the cap, whichever mod last overwrote the race.
//       Events missing from "caps" are held to 0.5 stagger (1.0 for power attacks) and no knockdown.
namespace Rules
{
	namespace
	{
		std::filesystem::path ConfigPath()
		{
			return std::filesystem::path("Data/SKSE/Plugins/ITBWildlife/rules.json");
		}

		Report               g_report;
		std::set<RE::FormID> g_seenAnimals, g_seenRaces;  // each animal / race counted once, whichever rules touch it

		std::string FileName(const RE::TESFile* a_f) { return a_f ? std::string(a_f->GetFilename()) : std::string(); }

		bool Lower(const std::string& a_s, const char* a_prefix)
		{
			std::string l = a_s;
			std::transform(l.begin(), l.end(), l.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return l.rfind(a_prefix, 0) == 0;
		}

		bool IsOurs(const std::string& a_n) { return Lower(a_n, "itb wildlife"); }

		bool IsOfficial(const std::string& a_n)
		{
			return Lower(a_n, "skyrim.esm") || Lower(a_n, "update.esm") || Lower(a_n, "dawnguard.esm") || Lower(a_n, "hearthfires.esm") ||
			       Lower(a_n, "dragonborn.esm") || Lower(a_n, "cc");
		}

		// Files that define / last change a record, in load order (first = origin, last = winner).
		void Sources(const RE::TESForm* a_f, std::vector<std::string>& a_out)
		{
			a_out.clear();
			if (a_f && a_f->sourceFiles.array) {
				for (const auto* f : *a_f->sourceFiles.array) {
					a_out.push_back(FileName(f));
				}
			}
		}

		// One animal that a rule edits: whose animal is it, and does a later plugin overwrite what ITB Wildlife.esp says?
		void NoteAnimal(const RE::TESForm* a_npc)
		{
			if (!a_npc || !g_seenAnimals.insert(a_npc->GetFormID()).second) {
				return;
			}
			std::vector<std::string> src;
			Sources(a_npc, src);
			if (src.empty()) {
				return;
			}
			if (!IsOfficial(src.front()) && !IsOurs(src.front())) {
				++g_report.foreignAnimals[src.front()];
			}
			bool ours = false;
			for (const auto& n : src) {
				ours = ours || IsOurs(n);
			}
			if (ours && !IsOurs(src.back())) {
				++g_report.overwrittenBy[src.back()];
			}
		}

		void NoteRace(const RE::TESRace* a_race)
		{
			if (!a_race || !g_seenRaces.insert(a_race->GetFormID()).second) {
				return;
			}
			std::vector<std::string> src;
			Sources(a_race, src);
			for (std::size_t i = 1; i < src.size(); ++i) {
				if (!IsOfficial(src[i]) && !IsOurs(src[i])) {
					++g_report.raceEditedBy[src[i]];
				}
			}
		}

		RE::TESForm* Find(const std::string& a_ref)
		{
			const auto bar = a_ref.find('|');
			if (bar == std::string::npos) {
				return nullptr;
			}
			std::uint32_t id = 0;
			try {
				id = static_cast<std::uint32_t>(std::stoul(a_ref.substr(bar + 1), nullptr, 16));
			} catch (...) {
				return nullptr;
			}
			return RE::TESDataHandler::GetSingleton()->LookupForm(id, a_ref.substr(0, bar));
		}

		struct Tally
		{
			int rules{ 0 }, changed{ 0 }, already{ 0 }, missing{ 0 };
		};

		void PackageListByRace(const nlohmann::json& a_rules, Tally& t)
		{
			struct Rule
			{
				RE::TESRace*     race;
				RE::BGSListForm* list;
				int              applied{ 0 };
				std::string      name;
			};
			std::vector<Rule> rules;
			for (const auto& r : a_rules) {
				auto* f0 = Find(r.value("race", ""));
				auto* f1 = Find(r.value("list", ""));
				auto* race = f0 ? f0->As<RE::TESRace>() : nullptr;
				auto* list = f1 ? f1->As<RE::BGSListForm>() : nullptr;
				if (!race || !list) {
					++t.missing;
					continue;
				}
				NoteRace(race);
				rules.push_back({ race, list, 0, r.value("_name", "") });
			}
			if (rules.empty()) {
				return;
			}
			const auto owner = [](RE::BGSListForm* a_l) {
				const auto* file = a_l ? a_l->GetFile(0) : nullptr;
				return file ? std::string(file->GetFilename()) : std::string();
			};
			int total = 0, skippedUnique = 0;
			for (auto* npc : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::TESNPC>()) {
				// templated NPCs take race and AI from their template
				if (!npc || !npc->race || npc->baseTemplateForm) {
					continue;
				}
				for (auto& r : rules) {
					if (npc->race != r.race) {
						continue;
					}
					if (npc->IsUnique()) {
						++skippedUnique;
						break;
					}
					NoteAnimal(npc);
					if (npc->defaultPackList == r.list) {
						++t.already;
						break;
					}
					const auto cur = owner(npc->defaultPackList);
					if (!cur.empty() && cur == owner(r.list)) {
						++t.already;
						break;
					}
					npc->defaultPackList = r.list;
					++r.applied;
					++total;
					++t.changed;
					break;
				}
			}
			SKSE::log::info("  package_list_by_race: {} creatures got a schedule list, {} unique creatures skipped", total, skippedUnique);
		}

		void AiByRace(const nlohmann::json& a_rules, Tally& t)
		{
			int total = 0;
			for (const auto& r : a_rules) {
				auto* f0 = Find(r.value("race", ""));
				auto* race = f0 ? f0->As<RE::TESRace>() : nullptr;
				if (!race) {
					++t.missing;
					continue;
				}
				NoteRace(race);
				const auto aggr = static_cast<RE::ACTOR_AGGRESSION>(r.value("aggression", 0));
				const auto conf = static_cast<RE::ACTOR_CONFIDENCE>(r.value("confidence", 0));
				const auto assi = static_cast<RE::ACTOR_ASSISTANCE>(r.value("assistance", 0));
				const bool setRadius = r.contains("aggroRadius");
				const bool radiusOn = r.value("aggroRadius", true);
				int        n = 0;
				for (auto* npc : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::TESNPC>()) {
					if (!npc || npc->race != race || npc->IsUnique()) {
						continue;
					}
					NoteAnimal(npc);
					const bool radiusOk = !setRadius || npc->aiData.aggroRadiusBehaviour == radiusOn;
					if (npc->GetAggressionLevel() == aggr && npc->GetConfidenceLevel() == conf && npc->GetAssistanceLevel() == assi && radiusOk) {
						++t.already;
						continue;
					}
					npc->SetAggressionLevel(aggr);
					npc->SetConfidenceLevel(conf);
					npc->SetAssistanceLevel(assi);
					if (setRadius) {
						npc->aiData.aggroRadiusBehaviour = radiusOn;
					}
					++n;
					++t.changed;
				}
				total += n;
				SKSE::log::info("  ai_by_race: {} {} NPC(s) changed", r.value("_name", std::string("?")), n);
			}
			SKSE::log::info("  ai_by_race: {} NPC(s) changed in total", total);
		}

		void AttackCaps(const nlohmann::json& a_rules, Tally& t)
		{
			int total = 0;
			for (const auto& r : a_rules) {
				auto* f0 = Find(r.value("race", ""));
				auto* race = f0 ? f0->As<RE::TESRace>() : nullptr;
				if (!race || !race->attackDataMap || !r.contains("caps") || !r["caps"].is_object()) {
					++t.missing;
					continue;
				}
				NoteRace(race);
				int n = 0;
				for (auto& entry : race->attackDataMap->attackDataMap) {
					auto* atk = entry.second.get();
					if (!atk) {
						continue;
					}
					const std::string ev = atk->event.c_str() ? atk->event.c_str() : "";
					const bool        power = atk->data.flags.any(RE::AttackData::AttackFlag::kPowerAttack);
					float             capS = power ? 1.0f : 0.5f;
					float             capK = 0.0f;
					const auto        it = r["caps"].find(ev);
					if (it != r["caps"].end() && it->is_array() && it->size() >= 2) {
						capS = (*it)[0].get<float>();
						capK = (*it)[1].get<float>();
					}
					bool changed = false;
					if (atk->data.staggerOffset > capS) {
						atk->data.staggerOffset = capS;
						changed = true;
					}
					if (atk->data.knockDown > capK) {
						atk->data.knockDown = capK;
						changed = true;
					}
					if (changed) {
						++n;
						++t.changed;
					} else {
						++t.already;
					}
				}
				total += n;
				if (n > 0) {
					SKSE::log::info("  attack_caps: {} {} attack(s) lowered", r.value("_name", std::string("?")), n);
				}
			}
			SKSE::log::info("  attack_caps: {} attack(s) lowered in total", total);
		}

		std::vector<std::string> Strings(const nlohmann::json& a_j, const char* a_key)
		{
			std::vector<std::string> out;
			if (a_j.contains(a_key) && a_j[a_key].is_array()) {
				for (const auto& v : a_j[a_key]) {
					if (v.is_string()) {
						out.push_back(v.get<std::string>());
					}
				}
			}
			return out;
		}

		// Foods keep their survival hunger effect even when another mod overwrote the food.
		void IngestibleEffects(const nlohmann::json& a_r, Tally& t)
		{
			auto* f0 = Find(a_r.value("form", ""));
			auto* alch = f0 ? f0->As<RE::AlchemyItem>() : nullptr;
			if (!alch) {
				++t.missing;
				return;
			}
			for (const auto& ref : Strings(a_r, "effects")) {
				auto* f1 = Find(ref);
				auto* base = f1 ? f1->As<RE::EffectSetting>() : nullptr;
				if (!base) {
					++t.missing;
					continue;
				}
				bool has = false;
				for (auto* e : alch->effects) {
					if (e && e->baseEffect == base) {
						has = true;
						break;
					}
				}
				if (has) {
					++t.already;
					continue;
				}
				auto* e = new RE::Effect();
				e->baseEffect = base;
				e->effectItem.magnitude = 0.0f;
				e->effectItem.area = 0;
				e->effectItem.duration = 0;
				e->cost = base->data.baseCost;
				alch->effects.push_back(e);
				++t.changed;
			}
		}

		// Raw meats join the game's raw-meat list so the survival food rules see them.
		void FormListAdd(const nlohmann::json& a_r, Tally& t)
		{
			auto* f0 = Find(a_r.value("list", ""));
			auto* list = f0 ? f0->As<RE::BGSListForm>() : nullptr;
			if (!list) {
				++t.missing;
				return;
			}
			for (const auto& ref : Strings(a_r, "items")) {
				auto* f = Find(ref);
				if (!f) {
					++t.missing;
					continue;
				}
				if (list->HasForm(f)) {
					++t.already;
					continue;
				}
				list->AddForm(f);
				++t.changed;
			}
		}

		nlohmann::json Load()
		{
			std::ifstream in(ConfigPath());
			if (!in) {
				return nlohmann::json::value_t::discarded;
			}
			return nlohmann::json::parse(in, nullptr, false, true);
		}
	}

	const Report& GetReport() { return g_report; }

	void Apply()
	{
		const auto j = Load();
		if (j.is_discarded() || !j.is_object()) {
			SKSE::log::warn("rules: no usable {} (idle)", ConfigPath().string());
			return;
		}
		Tally t;
		const auto run = [&](const char* a_key, auto a_fn) {
			if (j.contains(a_key) && j[a_key].is_array()) {
				for (const auto& r : j[a_key]) {
					++t.rules;
					try {
						a_fn(r, t);
					} catch (const std::exception& e) {
						SKSE::log::error("rule in {} failed: {}", a_key, e.what());
					}
				}
			}
		};
		run("ingestible_effects", IngestibleEffects);
		run("formlist_add", FormListAdd);
		if (j.contains("attack_caps") && j["attack_caps"].is_array()) {
			++t.rules;
			AttackCaps(j["attack_caps"], t);
		}
		if (j.contains("ai_by_race") && j["ai_by_race"].is_array()) {
			++t.rules;
			AiByRace(j["ai_by_race"], t);
		}
		if (j.contains("package_list_by_race") && j["package_list_by_race"].is_array()) {
			++t.rules;
			PackageListByRace(j["package_list_by_race"], t);
		}
		g_report.ran = true;
		g_report.ruleSets = t.rules;
		g_report.changed = t.changed;
		g_report.already = t.already;
		g_report.missing = t.missing;
		SKSE::log::info("rules: {} rule sets, {} changes applied, {} already in place, {} references missing", t.rules, t.changed, t.already, t.missing);
	}
}
