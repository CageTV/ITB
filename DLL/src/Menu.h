/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

namespace Menu
{
	inline constexpr const char* kVersion = "0.1.10";

	// Adds the "ITB Wildlife" page to SKSE Menu Framework (a no-op, with one log line, when that mod is not installed).
	void Register();
}
