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

#include "settings.hpp"

#include "taiga/settings_store.hpp"

namespace share::settings {

bool enabled() {
  return taiga::settingsStore()->value(kEnabled, true).toBool();
}

bool discordEnabled() {
  return taiga::settingsStore()->value(kDiscordEnabled, false).toBool();
}

bool webhookEnabled() {
  return taiga::settingsStore()->value(kWebhookEnabled, false).toBool();
}

std::vector<std::string> webhookHeaders() {
  return taiga::settingsStore()->stringList(kWebhookHeaders);
}

std::string webhookUrl() {
  return taiga::settingsStore()->value(kWebhookUrl).toString().toStdString();
}

void setEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kEnabled, enabled);
}

void setDiscordEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kDiscordEnabled, enabled);
}

void setWebhookEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kWebhookEnabled, enabled);
}

void setWebhookHeaders(const std::vector<std::string>& headers) {
  taiga::settingsStore()->setStringList(kWebhookHeaders, headers);
}

void setWebhookUrl(const std::string& url) {
  taiga::settingsStore()->setValue(kWebhookUrl, url);
}

}  // namespace share::settings
