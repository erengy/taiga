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
#include <chrono>
#include <optional>

#include "track/episode.hpp"
#include "track/update_state.hpp"
#include "track/update_trigger.hpp"

namespace track {

class UpdateSession final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(UpdateSession)

public:
  // Each tick counts as a second of watching. Tests can tick faster to skip waiting.
  explicit UpdateSession(QObject* parent,
                         std::chrono::milliseconds tickInterval = std::chrono::seconds{1});

  // Changes to settings apply to the current media too. Time already watched still counts towards
  // the delay. Whether media is outside library folders is decided when it starts.
  void init();

  const UpdateState& state() const;

  void accept();
  void cancel();

signals:
  void stateChanged(const track::UpdateState& state);
  void confirmationRequested(const track::UpdateState& state);

private:
  void onEpisodeChanged(std::optional<Episode> episode);
  void onMediaClosed();
  void tick();

  void evaluate();
  void commit(const Anime& item);
  void reset();
  void setState(const UpdateState& state);

  std::optional<Episode> episode_;
  std::chrono::seconds elapsed_{0};
  bool outsideLibrary_ = false;
  bool paused_ = false;
  bool dismissed_ = false;
  bool committed_ = false;
  bool notified_ = false;

  UpdateState state_;
  QTimer* timer_;
};

UpdateSession* updateSession();

}  // namespace track
