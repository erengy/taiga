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

#include <QFlags>
#include <array>
#include <string>

#include "base/chrono.hpp"

namespace anime::list {

enum class Status {
  NotInList,
  Watching,
  Completed,
  OnHold,
  Dropped,
  PlanToWatch,
};

// clang-format off
constexpr std::array<Status, 5> kStatuses{
  Status::Watching,
  Status::Completed,
  Status::OnHold,
  Status::Dropped,
  Status::PlanToWatch,
};
// clang-format on

constexpr int kUnknownId = 0;
constexpr int kScoreMax = 100;

enum class Field : unsigned {
  Episode = 1u << 0u,
  Score = 1u << 1u,
  Status = 1u << 2u,
  Rewatching = 1u << 3u,
  RewatchedTimes = 1u << 4u,
  DateStarted = 1u << 5u,
  DateCompleted = 1u << 6u,
  Notes = 1u << 7u,
};
Q_DECLARE_FLAGS(Fields, Field)

struct Entry {
  int64_t id = kUnknownId;
  int animeId = kUnknownId;
  int watchedEpisodes = 0;
  int score = 0;
  Status status = Status::NotInList;
  bool isPrivate = false;
  int rewatchedTimes = 0;
  bool rewatching = false;
  int rewatchingEp = 0;
  FuzzyDate dateStarted;
  FuzzyDate dateCompleted;
  std::time_t lastUpdated = 0;
  std::string notes;
  bool pendingDelete = false;
};

}  // namespace anime::list

Q_DECLARE_OPERATORS_FOR_FLAGS(anime::list::Fields)

using ListEntry = anime::list::Entry;
