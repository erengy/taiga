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

#include "configure.hpp"

#include <QCoreApplication>
#include <QLatin1StringView>
#include <QNetworkProxy>
#include <QSet>
#include <QString>
#include <algorithm>
#include <initializer_list>

#include "share/discord.hpp"
#include "share/http.hpp"
#include "sync/queue.hpp"
#include "sync/service.hpp"
#include "taiga/network.hpp"
#include "taiga/settings.hpp"
#include "track/media.hpp"
#include "track/update_session.hpp"

namespace app {

namespace {

using Key = taiga::Settings::Key;

QNetworkProxy proxy(const taiga::Settings& settings) {
  const auto host = QString::fromStdString(settings.proxyHost());
  if (host.isEmpty()) return QNetworkProxy{};

  QNetworkProxy proxy;
  proxy.setType(settings.proxyType());
  proxy.setHostName(host);
  if (const auto port = settings.proxyPort(); port >= 0) {
    proxy.setPort(static_cast<quint16>(port));
  }
  if (const auto username = settings.proxyUsername(); !username.empty()) {
    proxy.setUser(QString::fromStdString(username));
  }
  if (const auto password = settings.proxyPassword(); !password.empty()) {
    proxy.setPassword(QString::fromStdString(password));
  }

  return proxy;
}

// Passes the settings that changed, or all of them if `keys` is `nullptr`
void apply(const QSet<QString>* keys) {
  const auto affects = [keys](std::initializer_list<QLatin1StringView> relevantKeys) {
    if (!keys) return true;
    return std::ranges::any_of(relevantKeys,
                               [keys](QLatin1StringView key) { return keys->contains(key); });
  };

  const auto& settings = *taiga::settings();

  if (affects({Key::kProxyType, Key::kProxyHost, Key::kProxyPort, Key::kProxyUsername,
               Key::kProxyPassword})) {
    taiga::network()->setProxy(proxy(settings));
  }

  if (affects({Key::kSyncService})) {
    sync::setCurrentServiceId(
        sync::serviceIdFromSlug(QString::fromStdString(settings.syncService())));
  }

  if (affects({Key::kSyncEnabled})) {
    sync::queue()->setOptions({.enabled = settings.syncEnabled()});
  }

  if (affects({Key::kDetectionEnabled, Key::kDetectionInterval, Key::kDisabledPlayers,
               Key::kLibraryFolders, Key::kStreamingDetectionEnabled})) {
    track::media::detection()->setOptions({
        .enabled = settings.detectionEnabled(),
        .interval = settings.detectionInterval(),
        .streamingEnabled = settings.streamingDetectionEnabled(),
        .disabledPlayers = settings.disabledPlayers(),
        .libraryFolders = settings.libraryFolders(),
    });
  }

  if (affects({Key::kLibraryFolders, Key::kUpdateDelay, Key::kUpdateLibraryOnly,
               Key::kUpdatePauseWhenUnfocused, Key::kUpdateTrigger})) {
    track::updateSession()->setOptions({
        .delay = settings.updateDelay(),
        .trigger = settings.updateTrigger(),
        .pauseWhenUnfocused = settings.updatePauseWhenUnfocused(),
        .libraryOnly = settings.updateLibraryOnly(),
        .libraryFolders = settings.libraryFolders(),
    });
  }

  if (affects({Key::kAppTitleLanguage, Key::kSharingEnabled, Key::kDiscordEnabled})) {
    share::discord::presence()->setOptions({
        .enabled = settings.sharingEnabled() && settings.discordEnabled(),
        .titleLanguage = settings.appTitleLanguage(),
    });
  }

  if (affects({Key::kAppTitleLanguage, Key::kSharingEnabled, Key::kWebhookEnabled,
               Key::kWebhookHeaders, Key::kWebhookUrl})) {
    share::http::webhook()->setOptions({
        .enabled = settings.sharingEnabled() && settings.webhookEnabled(),
        .url = settings.webhookUrl(),
        .headers = settings.webhookHeaders(),
        .titleLanguage = settings.appTitleLanguage(),
    });
  }
}

}  // namespace

void configure() {
  apply(nullptr);

  QObject::connect(taiga::settings(), &taiga::Settings::changed, qApp,
                   [](const QSet<QString>& keys) { apply(&keys); });
}

}  // namespace app
