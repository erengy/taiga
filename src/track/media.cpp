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

#include "media.hpp"

#include <QCoreApplication>
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "track/episode.hpp"
#include "track/media_player.hpp"
#include "track/recognition.hpp"

namespace track::media {

namespace {

struct MediaFields {
  std::vector<std::string> files;
  std::string title;
  std::string url;
};

struct ResolvedMedia {
  Episode episode;
  std::optional<std::string> file;
};

#ifdef Q_OS_WINDOWS
anisthesia::Media flattenMedia(const anisthesia::win::Result& result) {
  anisthesia::Media media;

  for (const auto& item : result.media) {
    media.information.append_range(item.information);
  }

  return media;
}
#endif

MediaFields extractMediaFields(const anisthesia::Media& media) {
  MediaFields fields;

  for (const auto& information : media.information) {
    switch (information.type) {
      case anisthesia::MediaInfoType::File:
        fields.files.push_back(information.value);
        break;
      case anisthesia::MediaInfoType::Url:
        fields.url = information.value;
        break;
      case anisthesia::MediaInfoType::Title:
        if (fields.title.empty()) fields.title = information.value;
        break;
      case anisthesia::MediaInfoType::Unknown:
        // Always prefer window title over page title reported via UI Automation.
        fields.title = information.value;
        break;
      case anisthesia::MediaInfoType::Tab:
        break;
    }
  }

  return fields;
}

std::optional<ResolvedMedia> resolveMedia(const MediaFields& fields,
                                          const std::vector<std::string>& libraryFolders) {
  if (!fields.files.empty()) {
    // Players may have other files open (e.g. subtitles, external audio tracks,
    // resource files), so pick the first one that is a video file.
    for (const auto& file : fields.files) {
      const QFileInfo fileInfo{QString::fromStdString(file)};
      auto episode = track::recognition::parseFileInfo(fileInfo, libraryFolders);
      if (track::recognition::isVideoFile(episode)) {
        return ResolvedMedia{.episode = std::move(episode), .file = file};
      }
    }

    // Files are open, but none of them is a video (e.g. audio files). Don't
    // fall back to window title, which would describe the same file.
    return std::nullopt;
  }

  if (fields.title.empty()) return std::nullopt;

  return ResolvedMedia{.episode = track::recognition::parse(fields.title)};
}

}  // namespace

Detection::Detection(QObject* parent) : QObject(parent) {
  pollTimer_ = new QTimer(this);
  connect(pollTimer_, &QTimer::timeout, this, &Detection::poll);
}

const std::optional<Episode> Detection::getCurrentEpisode() const {
  return currentEpisode_;
}

const std::optional<std::string> Detection::getCurrentFile() const {
  return currentFile_;
}

const std::optional<Detection::media_t> Detection::getCurrentMedia() const {
  return currentMedia_;
}

const std::optional<Detection::player_t> Detection::getCurrentPlayer() const {
  return currentPlayer_;
}

bool Detection::init() {
  if (!parsePlayersData(players_)) {
    return false;
  }

  if (options_.enabled) setPollingEnabled(true);

  return true;
}

void Detection::setOptions(Options options) {
  const bool pollingChanged =
      options.enabled != options_.enabled || options.interval != options_.interval;
  options_ = std::move(options);

  // Polling starts in `init`, once players data is loaded.
  if (pollingChanged && !players_.empty()) setPollingEnabled(options_.enabled);
}

bool Detection::isEnabled() const {
  return options_.enabled;
}

void Detection::setPollingEnabled(bool enabled) {
#ifdef Q_OS_WINDOWS
  if (enabled) {
    pollTimer_->start(options_.interval);
  } else {
    pollTimer_->stop();
    reset();
  }
#endif
}

void Detection::poll() {
#ifdef Q_OS_WINDOWS
  const auto players =
      getEnabledPlayers(players_, options_.disabledPlayers, options_.streamingEnabled);

  static const auto mediaProc = [](const anisthesia::MediaInfo&) {
    return true;  // Accept all media
  };

  std::vector<anisthesia::win::Result> results;
  if (!anisthesia::win::GetResults(players, mediaProc, results)) {
    reset();
    return;
  }

  const auto resultIt = std::ranges::find_if(results, [this](const anisthesia::win::Result& r) {
    return r.window.handle == currentWindowHandle_;
  });
  const auto& result = resultIt != results.end() ? *resultIt : results.front();

  currentPlayer_ = result.player;
  currentMedia_ = flattenMedia(result);
  currentWindowHandle_ = result.window.handle;

  auto resolved = resolveMedia(extractMediaFields(*currentMedia_), options_.libraryFolders);
  if (!resolved) {
    reset();
    return;
  }

  currentFile_ = std::move(resolved->file);
  auto& episode = resolved->episode;

  const auto animeId = track::recognition::identify(episode);
  episode.setAnimeId(animeId);

  if (hasEpisodeChanged(episode)) {
    currentEpisode_ = episode;
    emit currentEpisodeChanged(episode);
  }
#endif
}

bool Detection::isMediaIdentified() const {
  return currentEpisode_.has_value() && currentEpisode_->animeId() != anime::kUnknownId;
}

bool Detection::isPlayerFocused() const {
#ifdef Q_OS_WINDOWS
  return currentWindowHandle_ && currentWindowHandle_ == static_cast<void*>(GetForegroundWindow());
#else
  return true;  // no way to tell yet
#endif
}

void Detection::setCurrentEpisodeAnimeId(int animeId) {
  if (!currentEpisode_) return;

  currentEpisode_->setAnimeId(animeId);
  emit currentEpisodeChanged(currentEpisode_);
}

void Detection::reset() {
  currentPlayer_.reset();
  currentMedia_.reset();
  currentFile_.reset();
  currentWindowHandle_ = nullptr;

  if (currentEpisode_) {
    currentEpisode_.reset();
    emit currentEpisodeChanged(std::nullopt);
  }
}

bool Detection::hasEpisodeChanged(const Episode& episode) const {
  if (!currentEpisode_) return true;
  if (currentEpisode_->animeId() != episode.animeId()) return true;

  return currentEpisode_->elements(anitomy::ElementKind::Episode) !=
         episode.elements(anitomy::ElementKind::Episode);
}

Detection* detection() {
  static auto instance = new Detection{qApp};
  return instance;
}

}  // namespace track::media
