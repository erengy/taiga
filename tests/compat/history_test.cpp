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

#include "compat/history.hpp"

#include <QDateTime>
#include <QTest>

#include "media/anime_history.hpp"

class HistoryTest : public QObject {
  Q_OBJECT

private slots:
  void readsItems() {
    const auto items = compat::v1::readHistory(path());
    QCOMPARE(items.size(), 3);

    // v1 stored local time
    const auto time = QDateTime{QDate{2023, 3, 3}, QTime{21, 30}}.toSecsSinceEpoch();
    QCOMPARE(items[0].animeId, 5114);
    QCOMPARE(items[0].episode, 63);
    QCOMPARE(items[0].time, time);
    QCOMPARE(items[1].episode, 64);
    QCOMPARE(items[2].time, 0);
  }

  void readsQueue() {
    const auto items = compat::v1::readQueue(path());
    QCOMPARE(items.size(), 3);

    const auto& update = items[0];
    QCOMPARE(update.animeId, 1);
    QVERIFY(!update.deleteEntry);
    QCOMPARE(update.time, QDateTime(QDate{2024, 5, 10}, QTime{20, 0}).toSecsSinceEpoch());
    QCOMPARE(update.episode, 6);
    QCOMPARE(update.status, anime::list::Status::Watching);
    QVERIFY(!update.score);
    QVERIFY(!update.notes);

    const auto& full = items[1];
    QCOMPARE(full.score, 90);
    QCOMPARE(full.rewatching, true);
    QCOMPARE(full.rewatchedTimes, 3);
    QCOMPARE(full.notes, "Again");
    QCOMPARE(full.dateStarted, FuzzyDate{"2024-05-11"});
    QCOMPARE(full.dateCompleted, FuzzyDate{"2024-05-12"});
    QVERIFY(!full.episode);

    const auto& remove = items[2];
    QCOMPARE(remove.animeId, 30);
    QVERIFY(remove.deleteEntry);
  }

  void missingFileIsEmpty() {
    QVERIFY(compat::v1::readHistory(TAIGA_TEST_DATA_DIR "/missing.xml").isEmpty());
    QVERIFY(compat::v1::readQueue(TAIGA_TEST_DATA_DIR "/missing.xml").isEmpty());
  }

private:
  static std::string path() {
    return TAIGA_TEST_DATA_DIR "/v1/user/history.xml";
  }
};

QTEST_APPLESS_MAIN(HistoryTest)
#include "history_test.moc"
