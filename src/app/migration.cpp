/**
 * Taiga
 * Copyright (C) 2010-2026, Eren Okka
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "migration.hpp"

#include <ctime>
#include <format>
#include <string>
#include <string_view>

#include "compat/anime.hpp"
#include "compat/history.hpp"
#include "compat/list.hpp"
#include "compat/settings.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_utils.hpp"
#include "media/settings.hpp"
#include "share/settings.hpp"
#include "sync/list_updates.hpp"
#include "sync/settings.hpp"
#include "taiga/accounts.hpp"
#include "taiga/path.hpp"
#include "taiga/settings.hpp"
#include "track/settings.hpp"
#include "track/update_trigger.hpp"

namespace app {

namespace {

std::string userPath(std::string_view fileName) {
  const auto service = sync::settings::service();
  return std::format("{}/v1/user/{}@{}/{}", taiga::getDataPath(),
                     taiga::accounts()->serviceUsername(service), service, fileName);
}

}  // namespace

void migrateSettingsFromV1() {
  const auto path = std::format("{}/v1/settings.xml", taiga::getDataPath());
  const auto v1 = compat::v1::readSettings(path);

  if (v1.appTitleLanguage) anime::settings::setTitleLanguage(*v1.appTitleLanguage);
  if (v1.detectionInterval) track::settings::setDetectionInterval(*v1.detectionInterval);
  if (v1.disabledPlayers) track::settings::setDisabledPlayers(*v1.disabledPlayers);
  if (v1.discordEnabled) share::settings::setDiscordEnabled(*v1.discordEnabled);
  if (v1.libraryFolders) track::settings::setLibraryFolders(*v1.libraryFolders);
  if (v1.proxyType) taiga::settings::setProxyType(*v1.proxyType);
  if (v1.proxyHost) taiga::settings::setProxyHost(*v1.proxyHost);
  if (v1.proxyPort) taiga::settings::setProxyPort(*v1.proxyPort);
  if (v1.proxyUsername) taiga::settings::setProxyUsername(*v1.proxyUsername);
  if (v1.proxyPassword) taiga::settings::setProxyPassword(*v1.proxyPassword);
  if (v1.sharingEnabled) share::settings::setEnabled(*v1.sharingEnabled);
  if (v1.streamingDetectionEnabled) {
    track::settings::setStreamingDetectionEnabled(*v1.streamingDetectionEnabled);
  }
  if (v1.syncService) sync::settings::setService(*v1.syncService);
  if (v1.updateDelay) track::settings::setUpdateDelay(*v1.updateDelay);
  if (v1.updateLibraryOnly) track::settings::setUpdateLibraryOnly(*v1.updateLibraryOnly);
  if (v1.updatePauseWhenUnfocused) {
    track::settings::setUpdatePauseWhenUnfocused(*v1.updatePauseWhenUnfocused);
  }
  if (v1.updateOnPlayerClose) {
    track::settings::setUpdateTrigger(*v1.updateOnPlayerClose ? track::UpdateTrigger::OnPlayerClose
                                                              : track::UpdateTrigger::AfterDelay);
  }

  const auto& accounts = *taiga::accounts();

  if (v1.anilistUsername) accounts.setAnilistUsername(*v1.anilistUsername);
  if (v1.anilistToken) accounts.setAnilistToken(*v1.anilistToken);
  if (v1.kitsuEmail) accounts.setKitsuEmail(*v1.kitsuEmail);
  if (v1.kitsuUsername) accounts.setKitsuUsername(*v1.kitsuUsername);
  if (v1.kitsuPassword) accounts.setKitsuPassword(*v1.kitsuPassword);
  if (v1.myanimelistUsername) accounts.setMyanimelistUsername(*v1.myanimelistUsername);
  if (v1.myanimelistAccessToken) accounts.setMyanimelistAccessToken(*v1.myanimelistAccessToken);
  if (v1.myanimelistRefreshToken) {
    accounts.setMyanimelistRefreshToken(*v1.myanimelistRefreshToken);
  }
}

void migrateDatabaseFromV1() {
  auto& db = *anime::db();

  db.updateItems(compat::v1::readAnimeDatabase(
      std::format("{}/v1/db/anime.xml", taiga::getDataPath()), sync::settings::service()));

  auto entries = compat::v1::readListEntries(userPath("anime.xml"));
  entries.removeIf([&db](const ListEntry& entry) { return !db.item(entry.animeId); });
  db.updateEntries(entries);

  const auto settingsPath = std::format("{}/v1/settings.xml", taiga::getDataPath());
  auto settings = compat::v1::readAnimeSettings(settingsPath);
  settings.removeIf([&db](const anime::Settings& item) { return !db.item(item.id); });
  db.updateSettings(settings);
}

void migrateHistoryFromV1() {
  anime::history()->add(compat::v1::readHistory(userPath("history.xml")));
}

// v1 kept the queue in its history file
void migrateQueueFromV1() {
  for (const auto& item : compat::v1::readQueue(userPath("history.xml"))) {
    if (item.deleteEntry) {
      sync::removeEntry(item.animeId);
      continue;
    }

    const auto* previous = anime::db()->entry(item.animeId);
    anime::list::Entry entry = previous ? *previous : anime::list::Entry{.animeId = item.animeId};

    if (item.episode) entry.watchedEpisodes = *item.episode;
    if (item.score) entry.score = *item.score;
    if (item.status) entry.status = *item.status;
    if (item.rewatching) entry.rewatching = *item.rewatching;
    if (item.rewatchedTimes) entry.rewatchedTimes = *item.rewatchedTimes;
    if (item.notes) entry.notes = *item.notes;
    if (item.dateStarted) entry.dateStarted = *item.dateStarted;
    if (item.dateCompleted) entry.dateCompleted = *item.dateCompleted;

    sync::saveEntry(entry, item.time ? item.time : std::time(nullptr));
  }
}

}  // namespace app
