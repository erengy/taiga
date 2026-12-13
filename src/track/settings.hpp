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
#include <chrono>
#include <string>
#include <vector>

#include "track/update_trigger.hpp"

// Settings that track owns, stored in settings.json
namespace track::settings {

inline constexpr QLatin1StringView kDetectionEnabled{"track.detection.enabled"};
inline constexpr QLatin1StringView kDetectionInterval{"track.detection.interval"};
inline constexpr QLatin1StringView kDisabledPlayers{"track.detection.disabledPlayers"};
inline constexpr QLatin1StringView kLibraryFolders{"library.folders"};
inline constexpr QLatin1StringView kStreamingDetectionEnabled{"track.detection.streaming.enabled"};
inline constexpr QLatin1StringView kUpdateDelay{"track.update.delay"};
inline constexpr QLatin1StringView kUpdateLibraryOnly{"track.update.libraryOnly"};
inline constexpr QLatin1StringView kUpdatePauseWhenUnfocused{"track.update.pauseWhenUnfocused"};
inline constexpr QLatin1StringView kUpdateTrigger{"track.update.trigger"};

inline constexpr std::chrono::seconds kUpdateDelayMin{10};
inline constexpr std::chrono::seconds kUpdateDelayMax{3600};

bool detectionEnabled();
std::chrono::milliseconds detectionInterval();
std::vector<std::string> disabledPlayers();
std::vector<std::string> libraryFolders();
bool streamingDetectionEnabled();
std::chrono::seconds updateDelay();
bool updateLibraryOnly();
bool updatePauseWhenUnfocused();
UpdateTrigger updateTrigger();

void setDetectionEnabled(bool enabled);
void setDetectionInterval(std::chrono::milliseconds interval);
void setDisabledPlayers(const std::vector<std::string>& players);
void setLibraryFolders(const std::vector<std::string>& folders);
void setStreamingDetectionEnabled(bool enabled);
void setUpdateDelay(std::chrono::seconds delay);
void setUpdateLibraryOnly(bool enabled);
void setUpdatePauseWhenUnfocused(bool enabled);
void setUpdateTrigger(UpdateTrigger trigger);

}  // namespace track::settings
