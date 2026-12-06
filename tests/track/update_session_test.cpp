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

#include "track/update_session.hpp"

#include <QSignalSpy>
#include <QTest>
#include <chrono>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list.hpp"
#include "sync/queue.hpp"
#include "track/episode.hpp"
#include "track/media.hpp"
#include "track/settings.hpp"
#include "utils/data_folder.hpp"

using Phase = track::UpdateState::Phase;
using Reason = track::UpdateDecision::Reason;
using namespace std::chrono_literals;

namespace {

constexpr int kAnimeId = 1;

track::Episode makeEpisode(const std::string& number, const int animeId = kAnimeId) {
  track::Episode episode;
  episode.addElement(anitomy::ElementKind::Title, "Title");
  if (!number.empty()) episode.addElement(anitomy::ElementKind::Episode, number);
  episode.setAnimeId(animeId);
  return episode;
}

void play(const std::optional<track::Episode>& episode) {
  emit track::media::detection() -> currentEpisodeChanged(episode);
}

int watchedEpisodes() {
  const auto* entry = anime::db()->entry(kAnimeId);
  return entry ? entry->watchedEpisodes : 0;
}

}  // namespace

class UpdateSessionTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
    anime::history()->init();
    sync::queue()->init();
    anime::db()->updateItem(Anime{.id = kAnimeId, .episodeCount = 12});
  }

  void init() {
    anime::db()->updateEntry(ListEntry{
        .animeId = kAnimeId,
        .watchedEpisodes = 2,
        .status = anime::list::Status::Watching,
    });
    sync::queue()->clear();
    track::settings::setUpdateDelay(track::settings::kUpdateDelayMin);
    track::settings::setUpdateTrigger(track::UpdateTrigger::AfterDelay);
    track::settings::setUpdatePauseWhenUnfocused(false);
    track::settings::setUpdateLibraryOnly(false);

    // A second of watching takes 10 ms
    session_ = std::make_unique<track::UpdateSession>(nullptr, 10ms);
    session_->init();
  }

  void cleanup() {
    session_.reset();
    QCoreApplication::processEvents();
  }

  void nextEpisodeCountsDown() {
    const QSignalSpy spy{session_.get(), &track::UpdateSession::stateChanged};
    play(makeEpisode("3"));

    QCOMPARE(spy.count(), 1);
    const auto& state = session_->state();
    QCOMPARE(state.phase, Phase::Countdown);
    QCOMPARE(state.remaining, track::settings::kUpdateDelayMin);
    QCOMPARE(state.animeId, kAnimeId);
    QCOMPARE(state.episode, 3);
    QCOMPARE(state.previousEpisode, 2);
    QVERIFY(!state.paused);
  }

  void countdownTicks() {
    track::settings::setUpdateDelay(60s);
    play(makeEpisode("3"));
    QTRY_VERIFY(session_->state().remaining < 60s);
    QCOMPARE(session_->state().phase, Phase::Countdown);
  }

  void acceptCommits() {
    play(makeEpisode("3"));
    session_->accept();

    QCOMPARE(session_->state().phase, Phase::Committed);
    QCOMPARE(session_->state().episode, 3);
    QCOMPARE(session_->state().previousEpisode, 2);
    QCOMPARE(watchedEpisodes(), 3);
    QVERIFY(sync::queue()->hasItem(kAnimeId));

    // Same episode again stays committed
    play(makeEpisode("3"));
    QCOMPARE(session_->state().phase, Phase::Committed);
  }

  void cancel() {
    play(makeEpisode("3"));
    session_->cancel();

    QCOMPARE(session_->state().phase, Phase::Cancelled);
    QCOMPARE(watchedEpisodes(), 2);
  }

  void cancelThenNextEpisode() {
    play(makeEpisode("3"));
    session_->cancel();
    play(makeEpisode("4"));

    QCOMPARE(session_->state().phase, Phase::Confirming);
    QCOMPARE(session_->state().reason, Reason::SkipsAhead);
  }

  void alreadyWatchedIsDenied() {
    play(makeEpisode("2"));

    QCOMPARE(session_->state().phase, Phase::Denied);
    QCOMPARE(session_->state().reason, Reason::AlreadyWatched);
    session_->accept();
    QCOMPARE(watchedEpisodes(), 2);
  }

  void skippingAheadAsksToConfirm() {
    play(makeEpisode("5"));

    QCOMPARE(session_->state().phase, Phase::Confirming);
    QCOMPARE(session_->state().reason, Reason::SkipsAhead);
    session_->accept();
    QCOMPARE(session_->state().phase, Phase::Committed);
    QCOMPARE(watchedEpisodes(), 5);
  }

  void unidentifiedEpisodeIsIdle() {
    play(makeEpisode("3", anime::kUnknownId));
    QCOMPARE(session_->state().phase, Phase::Idle);

    // Identifying it later continues the same session
    play(makeEpisode("3"));
    QCOMPARE(session_->state().phase, Phase::Countdown);
  }

  void closingMediaResets() {
    play(makeEpisode("3"));
    play(std::nullopt);

    QCOMPARE(session_->state(), track::UpdateState{});
    QCOMPARE(watchedEpisodes(), 2);
  }

  void closingMediaSoonStopsAsking() {
    play(makeEpisode("5"));
    play(std::nullopt);

    QCOMPARE(session_->state().phase, Phase::Idle);
  }

  void settingsChangeReevaluates() {
    play(makeEpisode("3"));
    track::settings::setUpdateDelay(60s);

    QTRY_VERIFY(session_->state().remaining > track::settings::kUpdateDelayMin);
  }

  void mediaWithoutFileIsNotOutsideLibrary() {
    track::settings::setLibraryFolders({"C:/Anime"});
    track::settings::setUpdateLibraryOnly(true);
    play(makeEpisode("3"));

    QCOMPARE(session_->state().phase, Phase::Countdown);
  }

  void commitsAfterDelay() {
    play(makeEpisode("3"));

    QTRY_COMPARE(session_->state().phase, Phase::Committed);
    QCOMPARE(watchedEpisodes(), 3);
  }

  void waitsForPlayerClose() {
    track::settings::setUpdateTrigger(track::UpdateTrigger::OnPlayerClose);
    play(makeEpisode("3"));

    QTRY_COMPARE(session_->state().phase, Phase::WaitingForClose);
    QCOMPARE(watchedEpisodes(), 2);

    play(std::nullopt);
    QCOMPARE(session_->state().phase, Phase::Committed);
    QCOMPARE(watchedEpisodes(), 3);
  }

private:
  test::DataFolder dataFolder_;
  std::unique_ptr<track::UpdateSession> session_;
};

QTEST_GUILESS_MAIN(UpdateSessionTest)
#include "update_session_test.moc"
