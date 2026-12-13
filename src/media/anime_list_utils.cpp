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

#include "anime_list_utils.hpp"

#include <QDate>
#include <algorithm>

#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_utils.hpp"

namespace anime::list {

float getProgressRatio(const Details* item, const Entry* entry) {
  const int watched = entry ? entry->watchedEpisodes : 0;
  if (!item || watched <= 0) return 0.0f;

  const int last = lastEpisodeNumber(*item, entry);
  const int total = estimateEpisodeCount(*item, last);
  if (total > 0) return std::min(watched / static_cast<float>(total), 1.0f);

  return std::min(0.8f, 0.8f * static_cast<float>(watched) / static_cast<float>(last));
}

int lastEpisodeNumber(const Details& item, const Entry* entry) {
  if (isFinishedAiring(item)) return item.episodeCount;

  return std::max({
      entry ? entry->watchedEpisodes : 0,
      item.lastAiredEpisode,
      estimateLastAiredEpisodeNumber(item),
  });
}

bool isInList(const Entry* entry) {
  // Pending removal counts as not being in list.
  return entry && entry->status != Status::NotInList && !entry->pendingDelete;
}

Entry entryWithEpisodeWatched(const Details& item, const Entry* entry, const int number) {
  auto updated = isInList(entry) ? *entry : Entry{.animeId = item.id};

  const bool isFinalEpisode = item.episodeCount > 0 && number == item.episodeCount;
  const FuzzyDate today{QDate::currentDate().toStdSysDays()};

  updated.watchedEpisodes = number;

  if (number == 1 && !updated.dateStarted) updated.dateStarted = today;
  if (isFinalEpisode && !updated.dateCompleted) updated.dateCompleted = today;

  if (updated.rewatching && isFinalEpisode) {
    updated.rewatching = false;
    updated.rewatchedTimes++;
  }

  if (isFinalEpisode) {
    updated.status = Status::Completed;
  } else if (!updated.rewatching) {
    updated.status = Status::Watching;
  }

  return updated;
}

}  // namespace anime::list
