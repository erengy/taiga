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

#include <QObject>
#include <QTimer>
#include <anisthesia.hpp>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "track/episode.hpp"

namespace track::media {

struct PlayerWindow {
  anisthesia::Player player;
  void* handle = nullptr;
  anisthesia::Media media;
};

struct DetectedMedia {
  PlayerWindow window;
  Episode episode;
  std::optional<std::string> file;
};

std::optional<DetectedMedia> detectMedia(std::vector<PlayerWindow> windows,
                                         const void* previousHandle);

class Detection final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(Detection)

public:
  using media_t = anisthesia::Media;
  using player_t = anisthesia::Player;

  Detection(QObject* parent);

  const std::optional<Episode> getCurrentEpisode() const;
  const std::optional<std::string> getCurrentFile() const;
  const std::optional<media_t> getCurrentMedia() const;
  const std::optional<player_t> getCurrentPlayer() const;

  bool init();

  bool isEnabled() const;

  bool isMediaIdentified() const;
  bool isPlayerFocused() const;
  void setCurrentEpisodeAnimeId(int animeId);

signals:
  void currentEpisodeChanged(std::optional<track::Episode> media);

private:
  void setPollingEnabled(bool enabled);
  void poll();
  void reset();

  bool hasEpisodeChanged(const Episode& episode) const;

  std::optional<Episode> currentEpisode_;
  std::optional<media_t> currentMedia_;
  std::optional<std::string> currentFile_;
  std::optional<player_t> currentPlayer_;
  void* currentWindowHandle_ = nullptr;
  std::vector<player_t> players_;

  QTimer* pollTimer_;
};

Detection* detection();

}  // namespace track::media
