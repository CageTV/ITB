/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Menu.h"
#include "Birds.h"
#include "Flee.h"
#include "Rules.h"
#include "Spawner.h"
#include "User.h"

#include <map>
#include <string>

#include "SKSEMenuFramework.h"

namespace Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		void Tip(const char* a_tip)
		{
			if (IsItemHovered()) {
				BeginTooltip();
				PushTextWrapPos(420.0f);
				TextUnformatted(a_tip);
				PopTextWrapPos();
				EndTooltip();
			}
		}

		const ImVec4 kGood{ 0.45f, 0.85f, 0.45f, 1.0f };
		const ImVec4 kWarn{ 1.0f, 0.75f, 0.30f, 1.0f };
		const ImVec4 kDim{ 0.65f, 0.65f, 0.65f, 1.0f };

		void Status(const char* a_what, bool a_on, const char* a_yes = "on", const char* a_no = "off")
		{
			Text("%s", a_what);
			SameLine(230.0f);
			TextColored(a_on ? kGood : kWarn, "%s", a_on ? a_yes : a_no);
		}

		void List(const char* a_header, const char* a_empty, const std::map<std::string, int>& a_m, const char* a_unit)
		{
			if (a_m.empty()) {
				Text("%s", a_header);
				SameLine();
				TextColored(kDim, "%s", a_empty);
				return;
			}
			std::string title = std::string(a_header) + " (" + std::to_string(a_m.size()) + ")";
			if (CollapsingHeader(title.c_str())) {
				for (const auto& [name, n] : a_m) {
					BulletText("%s  -  %d %s", name.c_str(), n, a_unit);
				}
			}
		}

		void RenderOverview()
		{
			static ImTextureID tex = nullptr;
			static int         tries = 0;
			if (!tex && tries < 30) {
				++tries;
				tex = SKSEMenuFramework::LoadTexture("Data\\Interface\\ITBWildlife\\logo.png");
			}
			if (tex) {
				const float x = (GetContentRegionAvail().x - 400.0f) * 0.5f;
				if (x > 0.0f) {
					SetCursorPosX(GetCursorPosX() + x);
				}
				Image(tex, ImVec2(400.0f, 174.0f));
			} else {
				SetWindowFontScale(1.6f);
				TextColored(ImVec4(0.95f, 0.78f, 0.35f, 1.0f), "ITB Wildlife");
				SetWindowFontScale(1.0f);
			}
			TextColored(kDim, "Version %s", kVersion);

			Spacing();
			SeparatorText("Status");
			const bool esp = RE::TESDataHandler::GetSingleton() && RE::TESDataHandler::GetSingleton()->LookupModByName("ITB Wildlife.esp");
			Status("ITB Wildlife.esp", esp, "loaded", "NOT loaded (animal packages are missing)");
			const auto& rep = Rules::GetReport();
			if (rep.ran) {
				Text("Animal rules");
				SameLine(230.0f);
				Text("%d rule sets: %d changes applied, %d already in place", rep.ruleSets, rep.changed, rep.already);
				if (rep.missing > 0) {
					SameLine();
					TextColored(kWarn, "(%d references missing)", rep.missing);
				}
			} else {
				Text("Animal rules");
				SameLine(230.0f);
				TextColored(kWarn, "did not run (rules.json missing or unreadable)");
			}
			Status("Ambient birds", Birds::Available() && Birds::Enabled(), "on", Birds::Available() ? "off" : "not configured");
			Status("Spawn points", Spawner::Available() && Spawner::Enabled(), "on", Spawner::Available() ? "off" : "not configured");
			Status("Fear of fire", Flee::Settings::GetSingleton()->bEnabled);

			Spacing();
			SeparatorText("Other mods");
			TextWrapped("Animals from other mods that ITB Wildlife changes the behaviour of (herd and schedule packages, flee-or-fight AI), listed by the plugin "
						"that adds them:");
			List("Animals added by", "none found", rep.foreignAnimals, "animal(s)");
			Spacing();
			TextWrapped("Plugins that overwrite animals ITB Wildlife.esp edits. Their version wins in the record; the rules above put ITB's behaviour back where they can:");
			List("Overwritten by", "no plugin overwrites ITB Wildlife.esp", rep.overwrittenBy, "animal(s)");
			Spacing();
			TextWrapped("Plugins that also edit a race ITB Wildlife handles (attacks, stats, behaviour):");
			List("Races also edited by", "none", rep.raceEditedBy, "race(s)");
			Spacing();
			TextColored(kDim, "The settings are on the next page.");
		}

		void Warning()
		{
			const ImVec4 red(1.0f, 0.35f, 0.30f, 1.0f);
			TextColored(red, "WARNING: do not use the console commands COC (center on cell) or COW (center on world) while the birds are on.");
			TextWrapped("They can crash the game, because the birds are still flying when the cell they are in is removed. Switch \"Birds on\" off "
						"BEFORE you use either command, and switch it back on once you have arrived.");
			Separator();
			Spacing();
		}

		void RenderSettings()
		{
			Warning();
			SeparatorText("Ambient birds");
			if (!Birds::Available()) {
				TextWrapped("No birds are configured (birds.json is missing or lists no species).");
			} else {
				bool on = Birds::Enabled();
				if (Checkbox("Birds on", &on)) {
					Birds::SetEnabled(on);
				}
				Tip("Pigeons, sparrows and crows that perch and fly around towns. Off: every bird is hidden (kept for reuse, never deleted) and no new "
					"one appears. It is saved, so it stays off after a restart.");
				Text("Birds in the world: %d", Birds::Count());
				if (Button("Park all birds now")) {
					Birds::ParkAll();
				}
				Tip("Hides every bird at the next quiet moment and lets them come back later.");
				Spacing();
			}

			Spacing();
			SeparatorText("Spawn points");
			if (!Spawner::Available()) {
				TextWrapped("No spawn points are configured.");
			} else {
				bool on = Spawner::Enabled();
				if (Checkbox("Spawn animals at the spawn points", &on)) {
					Spawner::SetEnabled(on);
				}
				Tip("The extra animals of ITB (forest turkeys, peacocks, city animals) that appear at fixed places. Off: nothing new spawns; "
					"animals already out stay until they leave. Saved.");
			}

			Spacing();
			SeparatorText("Fear of fire");
			auto* flee = Flee::Settings::GetSingleton();
			bool  fear = flee->bEnabled;
			if (Checkbox("Animals flee from torches and fire", &fear)) {
				flee->bEnabled = fear;
				User::Set("flee", fear);
			}
			Tip("Predators keep away from a lit torch or a fire spell, prey flees. Saved.");

			Spacing();
			Separator();
			TextWrapped("Plugin records (animal packages, herds, schedules) are not in this menu: they are part of ITB Wildlife.esp.");
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			SKSE::log::info("SKSE Menu Framework not found: ITB Wildlife has no menu page (the switches are in birds.json, points.json and user.json)");
			return;
		}
		SKSEMenuFramework::SetSection("ITB Wildlife");
		SKSEMenuFramework::AddSectionItem("Overview", RenderOverview);
		SKSEMenuFramework::AddSectionItem("Settings", RenderSettings);
		SKSE::log::info("Registered with SKSE Menu Framework {}", SKSEMenuFramework::GetMenuFrameworkVersion());
	}
}
