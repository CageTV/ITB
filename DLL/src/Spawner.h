/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

namespace Spawner
{
	// Reads Data/SKSE/Plugins/ITBWildlife/points.json and starts the spawn tick.
	void Init();

	// The in-game menu: spawn points on or off. Off spawns nothing new; animals already out stay. Kept in user.json.
	bool Available();
	bool Enabled();
	void SetEnabled(bool a_on);
	// The console was opened (a teleport such as `coc` may follow): hide every animal this module spawned.
	void OnConsoleOpened();
}
