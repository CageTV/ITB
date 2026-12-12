/*
 * ITB Wildlife
 * Copyright (c) 2026 CageTV
 *
 * Licensed under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Rules.h"
#include "Spawner.h"
#include "Birds.h"
#include "Flee.h"
#include "Menu.h"
#include "User.h"

namespace
{
	void SetupLog()
	{
		const auto dir = SKSE::log::log_directory();
		if (!dir) {
			return;
		}
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*dir / "ITBWildlife.log").string(), true);
		auto log = std::make_shared<spdlog::logger>("ITBWildlife", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		log->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
		spdlog::set_default_logger(std::move(log));
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		if (a_msg->type == SKSE::MessagingInterface::kPostLoadGame || a_msg->type == SKSE::MessagingInterface::kNewGame) {
			Birds::OnGameLoaded();
		}
		if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
			try {
				Rules::Apply();
			} catch (const std::exception& e) {
				SKSE::log::error("rules failed: {}", e.what());
			}
			try {
				Spawner::Init();
			} catch (const std::exception& e) {
				SKSE::log::error("spawner failed: {}", e.what());
			}
			try {
				Birds::Init();
			} catch (const std::exception& e) {
				SKSE::log::error("birds failed: {}", e.what());
			}
			if (const auto u = User::Get("flee")) {
				Flee::Settings::GetSingleton()->bEnabled = *u;
			}
			try {
				Menu::Register();
			} catch (const std::exception& e) {
				SKSE::log::error("menu failed: {}", e.what());
			}
			// fear of torches and fire: checked twice a second from a worker thread that posts one-shot game-thread tasks
			std::thread([]() {
				while (true) {
					std::this_thread::sleep_for(std::chrono::milliseconds(500));
					SKSE::GetTaskInterface()->AddTask([]() { Flee::FleeManager::GetSingleton()->OnTick(); });
				}
			}).detach();
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetupLog();
	SKSE::log::info("ITBWildlife 0.1.11, game {}", REL::Module::get().version().string());
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
