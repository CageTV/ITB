/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

#include <nlohmann/json.hpp>

#include <optional>

// The switches the in-game menu flips (birds, spawn points, fear of fire), kept in Data/SKSE/Plugins/ITBWildlife/user.json so they
// survive a restart. The JSON files shipped with the mod stay the defaults; a key in user.json wins over them.
namespace User
{
	inline std::filesystem::path Path() { return std::filesystem::path("Data/SKSE/Plugins/ITBWildlife/user.json"); }

	inline std::optional<bool> Get(const char* a_key)
	{
		std::ifstream in(Path());
		if (!in) {
			return std::nullopt;
		}
		const auto j = nlohmann::json::parse(in, nullptr, false, true);
		if (j.is_discarded() || !j.is_object() || !j.contains(a_key) || !j[a_key].is_boolean()) {
			return std::nullopt;
		}
		return j[a_key].get<bool>();
	}

	inline void Set(const char* a_key, bool a_value)
	{
		nlohmann::json j = nlohmann::json::object();
		{
			std::ifstream in(Path());
			if (in) {
				auto old = nlohmann::json::parse(in, nullptr, false, true);
				if (!old.is_discarded() && old.is_object()) {
					j = old;
				}
			}
		}
		j[a_key] = a_value;
		std::error_code ec;
		std::filesystem::create_directories(Path().parent_path(), ec);
		std::ofstream out(Path());
		out << j.dump(2);
	}
}
