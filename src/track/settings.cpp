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

#include <QtGlobal>
#include <algorithm>

#include "base/string.hpp"
#include "taiga/settings_store.hpp"

namespace track::settings {

bool detectionEnabled() {
  return taiga::settingsStore()->value(kDetectionEnabled, true).toBool();
}

std::chrono::milliseconds detectionInterval() {
  return std::chrono::milliseconds{taiga::settingsStore()->value(kDetectionInterval, 3000).toInt()};
}

std::vector<std::string> disabledPlayers() {
  return taiga::settingsStore()->stringList(kDisabledPlayers);
}

std::vector<std::string> libraryFolders() {
  return taiga::settingsStore()->stringList(kLibraryFolders);
}

bool streamingDetectionEnabled() {
  return taiga::settingsStore()->value(kStreamingDetectionEnabled, false).toBool();
}

std::chrono::seconds updateDelay() {
  const std::chrono::seconds delay{taiga::settingsStore()->value(kUpdateDelay, 120).toInt()};
  return std::clamp(delay, kUpdateDelayMin, kUpdateDelayMax);
}

bool updateLibraryOnly() {
  return taiga::settingsStore()->value(kUpdateLibraryOnly, false).toBool();
}

bool updatePauseWhenUnfocused() {
  return taiga::settingsStore()->value(kUpdatePauseWhenUnfocused, false).toBool();
}

UpdateTrigger updateTrigger() {
  const auto trigger = taiga::settingsStore()->value(kUpdateTrigger, u"afterDelay"_s).toString();
  if (trigger == u"onPlayerClose") return UpdateTrigger::OnPlayerClose;
  return UpdateTrigger::AfterDelay;
}

void setDetectionEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kDetectionEnabled, enabled);
}

void setDetectionInterval(const std::chrono::milliseconds interval) {
  taiga::settingsStore()->setValue(kDetectionInterval, static_cast<qint64>(interval.count()));
}

void setDisabledPlayers(const std::vector<std::string>& players) {
  taiga::settingsStore()->setStringList(kDisabledPlayers, players);
}

void setLibraryFolders(const std::vector<std::string>& folders) {
  taiga::settingsStore()->setStringList(kLibraryFolders, folders);
}

void setStreamingDetectionEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kStreamingDetectionEnabled, enabled);
}

void setUpdateDelay(const std::chrono::seconds delay) {
  taiga::settingsStore()->setValue(kUpdateDelay, static_cast<int>(delay.count()));
}

void setUpdateLibraryOnly(const bool enabled) {
  taiga::settingsStore()->setValue(kUpdateLibraryOnly, enabled);
}

void setUpdatePauseWhenUnfocused(const bool enabled) {
  taiga::settingsStore()->setValue(kUpdatePauseWhenUnfocused, enabled);
}

void setUpdateTrigger(const UpdateTrigger trigger) {
  const std::string slug = trigger == UpdateTrigger::OnPlayerClose ? "onPlayerClose" : "afterDelay";
  taiga::settingsStore()->setValue(kUpdateTrigger, slug);
}

}  // namespace track::settings
