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

#include "track/play.hpp"

#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "utils/data_folder.hpp"

using anime::list::Status;

class PlayTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
  }

  void init() {
    anime::db()->deleteEntry(1);
    anime::db()->deleteItem(1);
  }

  void nextEpisodeNumber_data() {
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<int>("watched");
    QTest::addColumn<Status>("status");
    QTest::addColumn<int>("number");

    QTest::newRow("not in list") << 12 << 0 << Status::NotInList << 1;
    QTest::newRow("watching") << 12 << 3 << Status::Watching << 4;
    QTest::newRow("completed") << 12 << 12 << Status::Completed << 1;
    QTest::newRow("unknown count") << 0 << 30 << Status::Watching << 31;
  }

  void nextEpisodeNumber() {
    QFETCH(const int, episodeCount);
    QFETCH(const int, watched);
    QFETCH(const Status, status);
    QFETCH(const int, number);

    addAnime(episodeCount, watched, status);
    QCOMPARE(track::nextEpisodeNumber(1), number);
  }

  void randomEpisodeNumber_data() {
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<int>("watched");
    QTest::addColumn<Status>("status");
    QTest::addColumn<int>("maxNumber");

    QTest::newRow("not in list") << 12 << 0 << Status::NotInList << 1;
    QTest::newRow("watching") << 12 << 3 << Status::Watching << 4;
    QTest::newRow("all watched") << 12 << 12 << Status::Watching << 12;
    QTest::newRow("completed") << 12 << 0 << Status::Completed << 12;
    QTest::newRow("completed, unknown count") << 0 << 30 << Status::Completed << 30;
    QTest::newRow("unknown count") << 0 << 30 << Status::Watching << 31;
  }

  void randomEpisodeNumber() {
    QFETCH(const int, episodeCount);
    QFETCH(const int, watched);
    QFETCH(const Status, status);
    QFETCH(const int, maxNumber);

    addAnime(episodeCount, watched, status);
    for (int i = 0; i < 100; ++i) {
      const auto number = track::randomEpisodeNumber(1);
      QVERIFY(number);
      QVERIFY2(*number >= 1 && *number <= maxNumber, qPrintable(QString::number(*number)));
    }
  }

  void unknownAnime() {
    QCOMPARE(track::nextEpisodeNumber(1), std::nullopt);
    QCOMPARE(track::randomEpisodeNumber(1), std::nullopt);
  }

private:
  static void addAnime(const int episodeCount, const int watched, const Status status) {
    anime::db()->updateItem(Anime{.id = 1, .episodeCount = episodeCount});
    if (status != Status::NotInList) {
      anime::db()->updateEntry(
          ListEntry{.animeId = 1, .watchedEpisodes = watched, .status = status});
    }
  }

  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(PlayTest)
#include "play_test.moc"
