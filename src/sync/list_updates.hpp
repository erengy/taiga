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

#include <ctime>

namespace anime::list {
struct Entry;
}

namespace sync {

// Saves the entry locally and queues it for synchronization. `time` is when the change was made.
// Watching a new episode is added to history.
void saveEntry(anime::list::Entry entry, std::time_t time = std::time(nullptr));

// Marks the entry and queues the removal.
void removeEntry(const int animeId);

}  // namespace sync
