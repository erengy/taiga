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

#include "recognition.hpp"

#include <QFileInfo>
#include <anitomy.hpp>
#include <format>
#include <utility>

#include "base/string.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "track/episode.hpp"
#include "track/recognition_cache.hpp"
#include "track/recognition_normalize.hpp"
#include "track/recognition_path.hpp"
#include "track/recognition_relations.hpp"
#include "track/recognition_validate.hpp"

namespace track::recognition {

namespace {

QString formatEpisodeRange(const std::pair<int, int>& range) {
  if (range.second > range.first) return u"%1-%2"_s.arg(range.first).arg(range.second);
  return QString::number(range.first);
}

// A fractional episode (e.g. `7.5`) is usually a recap or a special. Until relations can redirect
// them, they're moved into the title (e.g. `Title Episode 7.5`).
void moveFractionalEpisodeToTitle(Episode& episode) {
  const auto title = episode.element(anitomy::ElementKind::Title);
  const auto number = episode.element(anitomy::ElementKind::Episode);
  if (title.empty() || !number.contains('.')) return;

  episode.removeElements(anitomy::ElementKind::Title);
  episode.addElement(anitomy::ElementKind::Title, std::format("{} Episode {}", title, number));
  episode.removeElements(anitomy::ElementKind::Episode);
}

}  // namespace

Episode parse(std::string_view input, const anitomy::Options options) {
  Episode episode;

  auto elements = anitomy::parse(input, options);
  episode.setElements(elements);
  moveFractionalEpisodeToTitle(episode);

  return episode;
}

Episode parseFileInfo(const QFileInfo& info, const anitomy::Options options) {
  const auto fileName = info.fileName().toStdString();

  Episode episode = track::recognition::parse(fileName, options);

  if (!episode.contains(anitomy::ElementKind::Title)) {
    const auto parsed = parseParentDirectories(info);
    if (!parsed.title.empty()) {
      episode.addElement(anitomy::ElementKind::Title, parsed.title);
    }
    if (!parsed.season.empty() && !episode.contains(anitomy::ElementKind::Season)) {
      episode.addElement(anitomy::ElementKind::Season, parsed.season);
    }
    moveFractionalEpisodeToTitle(episode);
  }

  return episode;
}

int identify(Episode& episode) {
  cache()->init();

  const auto title = episode.element(anitomy::ElementKind::Title);
  const auto normalizedTitle = normalize(title);

  for (const auto& match : cache()->find(normalizedTitle)) {
    const auto item = anime::db()->item(match.id);
    if (!item) continue;

    if (!isValidEpisodeType(episode)) continue;

    if (!isValidEpisodeNumber(episode, *item)) {
      const auto range = episode.episodeNumberRange();
      if (!range) continue;

      const auto redirect = findRedirection(match.id, *range);
      if (!redirect) continue;

      qDebug() << u"Redirection: %1:%2 -> %3:%4"_s.arg(match.id)
                      .arg(formatEpisodeRange(*range))
                      .arg(redirect->id)
                      .arg(formatEpisodeRange(redirect->episodeRange));
      episode.setEpisodeNumberRange(redirect->episodeRange);
      return redirect->id;
    }

    return match.id;
  }

  return anime::kUnknownId;
}

bool isVideoFile(const Episode& episode) {
  // This relies on Anitomy tagging `FileExtension` only for video
  // container extensions.
  return episode.contains(anitomy::ElementKind::FileExtension);
}

}  // namespace track::recognition
