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

#include "recognition_index.hpp"

#include <algorithm>
#include <functional>

namespace track::recognition {

bool TitleIndex::empty() const {
  return matches_.empty();
}

std::vector<TitleIndex::Match> TitleIndex::find(const std::string& title) const {
  const auto it = matches_.find(title);
  if (it == matches_.end()) return {};

  auto matches = it->second;
  std::ranges::stable_sort(matches, std::ranges::greater{}, &Match::weight);
  return matches;
}

void TitleIndex::add(const int id, const std::string& title, const float weight) {
  auto& matches = matches_[title];

  const auto it = std::ranges::find(matches, id, &Match::id);

  if (it != matches.end()) {
    it->weight = std::max(it->weight, weight);
  } else {
    matches.push_back({.id = id, .weight = weight});
    titles_[id].push_back(title);
  }
}

void TitleIndex::remove(const int id) {
  const auto it = titles_.find(id);
  if (it == titles_.end()) return;

  for (const auto& title : it->second) {
    const auto matches = matches_.find(title);
    std::erase_if(matches->second, [id](const Match& match) { return match.id == id; });
    if (matches->second.empty()) matches_.erase(matches);
  }

  titles_.erase(it);
}

void TitleIndex::clear() {
  matches_.clear();
  titles_.clear();
}

}  // namespace track::recognition
