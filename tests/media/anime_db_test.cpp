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

#include "media/anime_db.hpp"

#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTest>
#include <format>

#include "utils/data_folder.hpp"

namespace {

Anime makeAnime(const int id) {
  Anime item;
  item.id = id;
  item.titles.romaji = std::format("Anime {}", id);
  item.episodeCount = 12;
  item.genres = {"Action", "Drama"};
  return item;
}

ListEntry makeEntry(const int animeId) {
  ListEntry entry;
  entry.animeId = animeId;
  entry.status = anime::list::Status::Watching;
  entry.watchedEpisodes = 5;
  entry.notes = "Notes";
  return entry;
}

}  // namespace

class AnimeDbTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
  }

  void init() {
    QFile::remove(databaseFile());
  }

  void itemsAndEntriesSurviveReload() {
    {
      anime::Database db{nullptr};
      db.init();
      db.updateItem(makeAnime(1));
      db.updateEntry(makeEntry(1));
    }

    anime::Database db{nullptr};
    db.init();

    const auto* item = db.item(1);
    QVERIFY(item);
    QCOMPARE(item->titles.romaji, "Anime 1");
    QCOMPARE(item->episodeCount, 12);
    QCOMPARE(item->genres, (std::vector<std::string>{"Action", "Drama"}));

    const auto* entry = db.entry(1);
    QVERIFY(entry);
    QCOMPARE(entry->status, anime::list::Status::Watching);
    QCOMPARE(entry->watchedEpisodes, 5);
    QCOMPARE(entry->notes, "Notes");
  }

  void deletedEntryStaysDeleted() {
    {
      anime::Database db{nullptr};
      db.init();
      db.updateItem(makeAnime(2));
      db.updateEntry(makeEntry(2));
      db.deleteEntry(2);
      QVERIFY(!db.entry(2));
    }

    anime::Database db{nullptr};
    db.init();

    QVERIFY(db.item(2));
    QVERIFY(!db.entry(2));
  }

  void entriesWithoutIdSurviveReload() {
    {
      anime::Database db{nullptr};
      db.init();
      db.updateEntries({makeEntry(3), makeEntry(4)});
    }

    anime::Database db{nullptr};
    db.init();

    QVERIFY(db.entry(3));
    QVERIFY(db.entry(4));
  }

  void legacyEntriesTableIsMigrated() {
    {
      auto legacyDb = QSqlDatabase::addDatabase("QSQLITE", "legacy_anime_db_test_connection");
      legacyDb.setDatabaseName(databaseFile());
      QVERIFY(legacyDb.open());

      QSqlQuery q{legacyDb};
      QVERIFY(
          q.exec("CREATE TABLE anime_list("
                 "  id INTEGER PRIMARY KEY,"
                 "  media_id INTEGER NOT NULL,"
                 "  progress INTEGER,"
                 "  date_start TEXT,"
                 "  date_end TEXT,"
                 "  score INTEGER,"
                 "  status INTEGER,"
                 "  private INTEGER,"
                 "  rewatched_times INTEGER,"
                 "  rewatching INTEGER,"
                 "  rewatching_ep INTEGER,"
                 "  notes TEXT,"
                 "  last_updated TEXT,"
                 "  pending_delete INTEGER NOT NULL DEFAULT 0"
                 ")"));
      QVERIFY(q.exec("INSERT INTO anime_list(id, media_id, progress, status) VALUES(0, 1, 5, 1)"));

      legacyDb.close();
    }
    QSqlDatabase::removeDatabase("legacy_anime_db_test_connection");

    {
      anime::Database db{nullptr};
      db.init();
      QVERIFY(db.entry(1));
      QCOMPARE(db.entry(1)->watchedEpisodes, 5);
      db.updateEntries({makeEntry(3), makeEntry(4)});
    }

    anime::Database db{nullptr};
    db.init();

    QVERIFY(db.entry(1));
    QVERIFY(db.entry(3));
    QVERIFY(db.entry(4));
  }

private:
  QString databaseFile() const {
    return dataFolder_.path() + "/media.sqlite";
  }

  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(AnimeDbTest)
#include "anime_db_test.moc"
