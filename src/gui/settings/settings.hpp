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
#include <Qt>
#include <string>

// Settings that gui owns, stored in settings.json
namespace anime::list {
enum class Status;
}

namespace gui::settings {

inline constexpr QLatin1StringView kCloseToTray{"app.closeToTray"};
inline constexpr QLatin1StringView kColorScheme{"app.colorScheme"};
inline constexpr QLatin1StringView kHideNsfw{"app.hideNsfw"};
inline constexpr QLatin1StringView kStartupListStatus{"app.startupListStatus"};
inline constexpr QLatin1StringView kStartInTray{"app.startInTray"};
inline constexpr QLatin1StringView kStyle{"app.style"};

inline constexpr QLatin1StringView kStyleSystem{"system"};

bool closeToTray();
Qt::ColorScheme colorScheme();
bool hideNsfw();
anime::list::Status startupListStatus();
bool startInTray();
std::string style();

void setCloseToTray(bool enabled);
void setColorScheme(Qt::ColorScheme scheme);
void setHideNsfw(bool enabled);
void setStartupListStatus(anime::list::Status status);
void setStartInTray(bool enabled);
void setStyle(const std::string& style);

}  // namespace gui::settings
