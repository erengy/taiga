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

#include "sync/list_updates.hpp"

#include <QTest>

#include "base/chrono.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list.hpp"
#include "sync/queue.hpp"
#include "utils/data_folder.hpp"

using anime::list::Entry;
using anime::list::Field;

namespace {

constexpr anime::list::Fields kAllFields{Field::Episode | Field::Score | Field::Status |
                                         Field::Rewatching | Field::RewatchedTimes |
                                         Field::DateStarted | Field::DateCompleted | Field::Notes};

}  // namespace

class ListUpdatesTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
    anime::history()->init();
    sync::queue()->init();
  }

  void init() {
    anime::db()->deleteEntry(1);
    anime::history()->clear();
    sync::queue()->clear();
  }

  void saveNewEntry() {
    sync::saveEntry(Entry{
        .animeId = 1,
        .watchedEpisodes = 3,
        .status = anime::list::Status::Watching,
        .dateStarted = FuzzyDate{"2024-01-02"},
    });

    const auto* entry = anime::db()->entry(1);
    QVERIFY(entry);
    QCOMPARE(entry->watchedEpisodes, 3);
    QVERIFY(entry->lastUpdated > 0);

    const auto* item = sync::queue()->currentItem();
    QVERIFY(item);
    QCOMPARE(item->animeId, 1);
    QCOMPARE(item->dirty, Field::Episode | Field::Status | Field::DateStarted);

    const auto& history = anime::history()->items();
    QCOMPARE(history.size(), 1);
    QCOMPARE(history[0].animeId, 1);
    QCOMPARE(history[0].episode, 3);
    QCOMPARE(history[0].time, entry->lastUpdated);
  }

  void saveEntryAtTime() {
    sync::saveEntry(Entry{.animeId = 1, .watchedEpisodes = 3}, 1700000000);

    QCOMPARE(anime::db()->entry(1)->lastUpdated, 1700000000);
    QCOMPARE(anime::history()->items().size(), 1);
    QCOMPARE(anime::history()->items()[0].time, 1700000000);
  }

  void saveChangedFields() {
    anime::db()->updateEntry(Entry{.id = 10, .animeId = 1, .watchedEpisodes = 3, .score = 70});

    auto entry = *anime::db()->entry(1);
    entry.score = 80;
    entry.notes = "Notes";
    sync::saveEntry(entry);

    QCOMPARE(sync::queue()->currentItem()->dirty, Field::Score | Field::Notes);
    QCOMPARE(anime::db()->entry(1)->score, 80);
    QVERIFY(anime::history()->items().isEmpty());
  }

  void saveUnchangedEntry() {
    anime::db()->updateEntry(Entry{.id = 10, .animeId = 1, .watchedEpisodes = 3});

    sync::saveEntry(*anime::db()->entry(1));

    QCOMPARE(sync::queue()->count(), 0);
    QCOMPARE(anime::db()->entry(1)->lastUpdated, 0);
  }

  void saveEntryWithoutEpisodeSkipsHistory() {
    anime::db()->updateEntry(Entry{.animeId = 1, .watchedEpisodes = 3});

    auto entry = *anime::db()->entry(1);
    entry.watchedEpisodes = 0;
    sync::saveEntry(entry);

    QCOMPARE(sync::queue()->currentItem()->dirty, Field::Episode);
    QVERIFY(anime::history()->items().isEmpty());
  }

  void saveEntryPendingDelete() {
    anime::db()->updateEntry(Entry{.id = 10, .animeId = 1, .watchedEpisodes = 3});
    sync::removeEntry(1);

    auto entry = *anime::db()->entry(1);
    entry.watchedEpisodes = 4;
    sync::saveEntry(entry);

    const auto* saved = anime::db()->entry(1);
    QVERIFY(!saved->pendingDelete);
    QCOMPARE(saved->id, 10);
    QCOMPARE(sync::queue()->count(), 1);
    QCOMPARE(sync::queue()->currentItem()->dirty, kAllFields);
  }

  void saveRemovedEntryWithSameFields() {
    anime::db()->updateEntry(Entry{.id = 10, .animeId = 1, .watchedEpisodes = 3});
    sync::removeEntry(1);

    auto entry = *anime::db()->entry(1);
    entry.pendingDelete = false;
    sync::saveEntry(entry);

    QVERIFY(!anime::db()->entry(1)->pendingDelete);
    QCOMPARE(sync::queue()->currentItem()->dirty, kAllFields);
  }

  void saveRemovedEntryAnew() {
    anime::db()->updateEntry(Entry{.id = 10, .animeId = 1, .watchedEpisodes = 3});
    sync::removeEntry(1);

    sync::saveEntry(Entry{.animeId = 1, .watchedEpisodes = 1});

    const auto* saved = anime::db()->entry(1);
    QCOMPARE(saved->id, 10);
    QCOMPARE(saved->watchedEpisodes, 1);
    QCOMPARE(sync::queue()->currentItem()->dirty, kAllFields);
  }

  void removeEntry() {
    anime::db()->updateEntry(Entry{.id = 10, .animeId = 1, .watchedEpisodes = 3});
    sync::queue()->push(1, Field::Score);

    sync::removeEntry(1);

    const auto* entry = anime::db()->entry(1);
    QVERIFY(entry);
    QVERIFY(entry->pendingDelete);
    QVERIFY(entry->lastUpdated > 0);
    QCOMPARE(sync::queue()->count(), 1);
    QVERIFY(!sync::queue()->currentItem()->dirty);
  }

  void removeMissingEntry() {
    sync::removeEntry(1);

    QVERIFY(!anime::db()->entry(1));
    QCOMPARE(sync::queue()->count(), 0);
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(ListUpdatesTest)
#include "list_updates_test.moc"
