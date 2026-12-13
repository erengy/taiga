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

#pragma once

#include <QList>
#include <QNetworkProxy>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "media/anime.hpp"
#include "media/anime_settings.hpp"

namespace compat::v1 {

struct Settings {
  // Settings
  std::optional<anime::TitleLanguage> appTitleLanguage;
  std::optional<std::chrono::seconds> detectionInterval;
  std::optional<std::vector<std::string>> disabledPlayers;
  std::optional<bool> discordEnabled;
  std::optional<std::vector<std::string>> libraryFolders;
  std::optional<QNetworkProxy::ProxyType> proxyType;
  std::optional<std::string> proxyHost;
  std::optional<int> proxyPort;
  std::optional<std::string> proxyUsername;
  std::optional<std::string> proxyPassword;
  std::optional<bool> sharingEnabled;
  std::optional<bool> streamingDetectionEnabled;
  std::optional<std::string> syncService;
  std::optional<std::chrono::seconds> updateDelay;
  std::optional<bool> updateLibraryOnly;
  std::optional<bool> updatePauseWhenUnfocused;
  std::optional<bool> updateOnPlayerClose;

  // Accounts
  std::optional<std::string> anilistUsername;
  std::optional<std::string> anilistToken;
  std::optional<std::string> kitsuEmail;
  std::optional<std::string> kitsuUsername;
  std::optional<std::string> kitsuPassword;
  std::optional<std::string> myanimelistUsername;
  std::optional<std::string> myanimelistAccessToken;
  std::optional<std::string> myanimelistRefreshToken;
};

Settings readSettings(const std::string& path);

QList<anime::Settings> readAnimeSettings(const std::string& path);

}  // namespace compat::v1
