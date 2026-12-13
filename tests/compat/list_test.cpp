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

#include "compat/list.hpp"

#include <QTest>

class ListTest : public QObject {
  Q_OBJECT

private slots:
  void readsAllFields() {
    const auto entries = compat::v1::readListEntries(TAIGA_TEST_DATA_DIR "/v1/user/anime.xml");
    QCOMPARE(entries.size(), 2);

    const auto& entry = entries[0];
    QCOMPARE(entry.animeId, 5114);
    QCOMPARE(entry.id, 123456789);
    QCOMPARE(entry.watchedEpisodes, 64);
    QCOMPARE(entry.dateStarted, FuzzyDate{"2023-01-02"});
    QCOMPARE(entry.dateCompleted, FuzzyDate{"2023-03-04"});
    QCOMPARE(entry.score, 100);
    QCOMPARE(entry.status, anime::list::Status::Completed);
    QVERIFY(entry.isPrivate);
    QCOMPARE(entry.rewatchedTimes, 2);
    QVERIFY(!entry.rewatching);
    QCOMPARE(entry.notes, "Best & brightest");
    QCOMPARE(entry.lastUpdated, 1700000000);
  }

  void readsEmptyAndPartialValues() {
    const auto entries = compat::v1::readListEntries(TAIGA_TEST_DATA_DIR "/v1/user/anime.xml");
    QCOMPARE(entries.size(), 2);

    const auto& entry = entries[1];
    QCOMPARE(entry.animeId, 1);
    QCOMPARE(entry.id, anime::list::kUnknownId);
    QCOMPARE(entry.dateStarted, FuzzyDate{"2024-05-00"});
    QVERIFY(entry.dateCompleted.empty());
    QCOMPARE(entry.status, anime::list::Status::Watching);
    QVERIFY(entry.rewatching);
    QCOMPARE(entry.rewatchingEp, 3);
    QVERIFY(entry.notes.empty());
    QCOMPARE(entry.lastUpdated, 0);
  }

  void missingFileIsEmpty() {
    QVERIFY(compat::v1::readListEntries(TAIGA_TEST_DATA_DIR "/missing.xml").isEmpty());
  }
};

QTEST_APPLESS_MAIN(ListTest)
#include "list_test.moc"
