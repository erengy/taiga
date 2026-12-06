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

#include <QLatin1StringView>
#include <string>
#include <vector>

// Settings that share owns, stored in settings.json
namespace share::settings {

inline constexpr QLatin1StringView kDiscordEnabled{"sharing.discord.enabled"};
inline constexpr QLatin1StringView kEnabled{"sharing.enabled"};
inline constexpr QLatin1StringView kWebhookEnabled{"sharing.webhook.enabled"};
inline constexpr QLatin1StringView kWebhookHeaders{"sharing.webhook.headers"};
inline constexpr QLatin1StringView kWebhookUrl{"sharing.webhook.url"};

// Turns all sharing on or off, regardless of the settings of each method
bool enabled();
bool discordEnabled();
bool webhookEnabled();
std::vector<std::string> webhookHeaders();  // in "Name: value" format
std::string webhookUrl();

void setEnabled(bool enabled);
void setDiscordEnabled(bool enabled);
void setWebhookEnabled(bool enabled);
void setWebhookHeaders(const std::vector<std::string>& headers);
void setWebhookUrl(const std::string& url);

}  // namespace share::settings
