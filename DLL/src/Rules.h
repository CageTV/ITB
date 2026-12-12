/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

#include <map>
#include <string>
#include <vector>

namespace Rules
{
	// Reads Data/SKSE/Plugins/ITBWildlife/rules.json and makes sure the animal records still have what ITB Wildlife.esp
	// gives them, even when a later mod overwrote them. Runs once at kDataLoaded. Every rule is idempotent.
	void Apply();

	// What Apply found, for the Overview page of the menu. Filled once at kDataLoaded, read afterwards.
	struct Report
	{
		bool                       ran{ false };
		int                        ruleSets{ 0 }, changed{ 0 }, already{ 0 }, missing{ 0 };
		std::map<std::string, int> foreignAnimals;  // plugin that defines the animal -> animals of that plugin ITB changes (not vanilla, not ITB)
		std::map<std::string, int> overwrittenBy;   // plugin that wins over ITB Wildlife.esp -> animals ITB edits that it overwrites
		std::map<std::string, int> raceEditedBy;    // plugin that also edits a race ITB handles -> races
	};
	const Report& GetReport();
}
