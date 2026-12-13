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

#include "recognition_relations.hpp"

#include <anime_relations.hpp>
#include <format>

#include "base/file.hpp"
#include "base/log.hpp"
#include "base/string.hpp"
#include "sync/service.hpp"
#include "taiga/path.hpp"

namespace track::recognition {

namespace {

const anime_relations::Map& relations() {
  static const auto instance = [] {
    const auto path = u"%1/anime-relations.txt"_s.arg(taiga::getDataPath());

    const auto contents = base::readFile(path);
    if (contents.isEmpty()) {
      qWarning() << "Could not read anime relations data:" << path;
    }

    const auto document = anime_relations::parse_document(contents.toStdString());

    for (const auto& [line, kind, text] : document.errors) {
      qWarning() << std::format("Could not parse anime relations data at line {} ({}):", line, kind)
                 << text;
    }

    return anime_relations::Map{document};
  }();

  return instance;
}

std::optional<anime_relations::Service> relationsService(const sync::ServiceId serviceId) {
  switch (serviceId) {
    case sync::ServiceId::MyAnimeList:
      return anime_relations::Service::MyAnimeList;
    case sync::ServiceId::Kitsu:
      return anime_relations::Service::Kitsu;
    case sync::ServiceId::AniList:
      return anime_relations::Service::AniList;
    default:
      return std::nullopt;
  }
}

}  // namespace

std::optional<Redirection> findRedirection(const int id, const std::pair<int, int>& episodeRange) {
  const auto service = relationsService(sync::currentServiceId());
  if (!service) return std::nullopt;

  const auto redirection =
      relations().find(*service, id, {episodeRange.first, episodeRange.second});
  if (!redirection) return std::nullopt;

  return Redirection{
      .id = redirection->id,
      .episodeRange = {redirection->episodes.first, redirection->episodes.last},
  };
}

}  // namespace track::recognition
