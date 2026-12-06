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

#include "base/string.hpp"
#include "taiga/settings_store.hpp"

namespace sync::settings {

bool enabled() {
  return taiga::settingsStore()->value(kEnabled, true).toBool();
}

std::string service() {
  return taiga::settingsStore()->value(kService, u"anilist"_s).toString().toStdString();
}

void setEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kEnabled, enabled);
}

void setService(const std::string& service) {
  taiga::settingsStore()->setValue(kService, service);
}

}  // namespace sync::settings
