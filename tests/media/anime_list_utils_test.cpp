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

#include "media/anime_list_utils.hpp"

#include <QDate>
#include <QTest>

#include "media/anime.hpp"
#include "media/anime_list.hpp"

using anime::list::Status;

namespace {

FuzzyDate today() {
  return FuzzyDate{QDate::currentDate().toStdSysDays()};
}

}  // namespace

class AnimeListUtilsTest : public QObject {
  Q_OBJECT

private slots:
  void getProgressRatio_data() {
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<int>("lastAiredEpisode");
    QTest::addColumn<int>("watched");
    QTest::addColumn<float>("ratio");

    QTest::newRow("known count") << 24 << 0 << 6 << 0.25f;
    QTest::newRow("watched more than count") << 12 << 0 << 15 << 1.0f;
    QTest::newRow("nothing watched") << 0 << 0 << 0 << 0.0f;
    QTest::newRow("estimated as 12") << 0 << 0 << 3 << 0.25f;
    QTest::newRow("estimated as 26") << 0 << 0 << 13 << 0.5f;
    QTest::newRow("estimated as 52") << 0 << 0 << 26 << 0.5f;
    QTest::newRow("estimated from last aired") << 0 << 20 << 13 << 0.5f;
    QTest::newRow("too long to estimate") << 0 << 100 << 50 << 0.4f;
    QTest::newRow("too long, caught up") << 0 << 0 << 60 << 0.8f;
    QTest::newRow("unknown count") << anime::kUnknownEpisodeCount << 0 << 3 << 0.25f;
  }

  void getProgressRatio() {
    QFETCH(const int, episodeCount);
    QFETCH(const int, lastAiredEpisode);
    QFETCH(const int, watched);
    QFETCH(const float, ratio);

    const Anime item{.episodeCount = episodeCount, .lastAiredEpisode = lastAiredEpisode};
    const ListEntry entry{.watchedEpisodes = watched};
    QCOMPARE(anime::list::getProgressRatio(&item, &entry), ratio);
  }

  void getProgressRatioWithoutItem() {
    const ListEntry entry{.watchedEpisodes = 3};
    QCOMPARE(anime::list::getProgressRatio(nullptr, &entry), 0.0f);
  }

  void isInList() {
    const ListEntry notInList{.status = Status::NotInList};
    const ListEntry pendingDelete{.status = Status::Watching, .pendingDelete = true};
    const ListEntry watching{.status = Status::Watching};

    QVERIFY(!anime::list::isInList(nullptr));
    QVERIFY(!anime::list::isInList(&notInList));
    QVERIFY(!anime::list::isInList(&pendingDelete));
    QVERIFY(anime::list::isInList(&watching));
  }

  void watchingFirstEpisodeStartsEntry() {
    const Anime item{.id = 1, .episodeCount = 12};
    const auto entry = anime::list::entryWithEpisodeWatched(item, nullptr, 1);
    QCOMPARE(entry.animeId, 1);
    QCOMPARE(entry.watchedEpisodes, 1);
    QCOMPARE(entry.status, Status::Watching);
    QCOMPARE(entry.dateStarted, today());
    QVERIFY(entry.dateCompleted.empty());
  }

  void existingStartDateIsKept() {
    const Anime item{.id = 1, .episodeCount = 12};
    const ListEntry existing{.status = Status::PlanToWatch, .dateStarted = FuzzyDate{"2020-01-01"}};
    const auto entry = anime::list::entryWithEpisodeWatched(item, &existing, 1);
    QCOMPARE(entry.status, Status::Watching);
    QCOMPARE(entry.dateStarted, FuzzyDate{"2020-01-01"});
  }

  void entryPendingDeleteStartsOver() {
    const Anime item{.id = 1, .episodeCount = 12};
    const ListEntry existing{
        .id = 5, .watchedEpisodes = 8, .status = Status::Watching, .pendingDelete = true};
    const auto entry = anime::list::entryWithEpisodeWatched(item, &existing, 1);
    QCOMPARE(entry.id, anime::list::kUnknownId);
    QVERIFY(!entry.pendingDelete);
  }

  void watchingFinalEpisodeCompletesEntry() {
    const Anime item{.id = 1, .episodeCount = 12};
    const ListEntry existing{.watchedEpisodes = 11, .status = Status::Watching};
    const auto entry = anime::list::entryWithEpisodeWatched(item, &existing, 12);
    QCOMPARE(entry.status, Status::Completed);
    QCOMPARE(entry.dateCompleted, today());
    QCOMPARE(entry.rewatchedTimes, 0);
  }

  void unknownCountNeverCompletes() {
    const Anime item{.id = 1, .episodeCount = 0};
    const ListEntry existing{.watchedEpisodes = 11, .status = Status::Watching};
    const auto entry = anime::list::entryWithEpisodeWatched(item, &existing, 12);
    QCOMPARE(entry.status, Status::Watching);
    QVERIFY(entry.dateCompleted.empty());
  }

  void rewatchingKeepsStatusUntilFinalEpisode() {
    const Anime item{.id = 1, .episodeCount = 12};
    const ListEntry existing{
        .watchedEpisodes = 3,
        .status = Status::Completed,
        .rewatchedTimes = 1,
        .rewatching = true,
        .dateCompleted = FuzzyDate{"2020-01-01"},
    };

    const auto midway = anime::list::entryWithEpisodeWatched(item, &existing, 4);
    QCOMPARE(midway.status, Status::Completed);
    QVERIFY(midway.rewatching);

    const auto finished = anime::list::entryWithEpisodeWatched(item, &midway, 12);
    QCOMPARE(finished.status, Status::Completed);
    QVERIFY(!finished.rewatching);
    QCOMPARE(finished.rewatchedTimes, 2);
    QCOMPARE(finished.dateCompleted, FuzzyDate{"2020-01-01"});
  }
};

QTEST_APPLESS_MAIN(AnimeListUtilsTest)
#include "anime_list_utils_test.moc"
