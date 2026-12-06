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

// Settings that sync owns, stored in settings.json
namespace sync::settings {

inline constexpr QLatin1StringView kEnabled{"sync.enabled"};
inline constexpr QLatin1StringView kService{"sync.service"};

// Whether changes are synchronized automatically
bool enabled();
// Slug of the service to synchronize with (see `currentServiceId`)
std::string service();

void setEnabled(bool enabled);
void setService(const std::string& service);

}  // namespace sync::settings
