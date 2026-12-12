/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

namespace Birds
{
	// Reads Data/SKSE/Plugins/ITBWildlife/birds.json and starts the bird tick (ambient pigeons, sparrows and crows
	// that perch on roofs, fences, rocks and trees and fly between them). Own design, vanilla critter animation graph.
	void Init();
	// Removes birds left in the world by an earlier session (dynamic references of our bird species).
	void OnGameLoaded();

	// The in-game menu: birds on or off while playing. Off parks every bird (disabled, kept for reuse, never deleted) and spawns no more;
	// on starts them again. The choice is kept in user.json. Safe to call from any thread.
	bool Available();  // birds.json lists species, so the switch means something
	bool Enabled();
	void SetEnabled(bool a_on);
	int  Count();      // birds in the world now (as of the last tick)
	void ParkAll();    // park every bird now, whatever the switch says
}
