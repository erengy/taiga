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

#include "media/anime_history.hpp"

#include <QSignalSpy>
#include <QTest>

#include "media/anime_db.hpp"
#include "utils/data_folder.hpp"

class AnimeHistoryTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    // History uses the database's connection
    db_.init();
  }

  void init() {
    anime::History history{nullptr};
    history.init();
    history.clear();
  }

  void addedItemsSurviveReload() {
    {
      anime::History history{nullptr};
      history.init();
      const QSignalSpy spy{&history, &anime::History::changed};
      history.add(1, 3, 1000);
      history.add(
          {{.animeId = 2, .episode = 1, .time = 2000}, {.animeId = 2, .episode = 2, .time = 3000}});
      QCOMPARE(spy.count(), 2);
    }

    anime::History history{nullptr};
    history.init();
    const auto& items = history.items();
    QCOMPARE(items.size(), 3);
    QCOMPARE(items[0].animeId, 1);
    QCOMPARE(items[0].episode, 3);
    QCOMPARE(items[0].time, 1000);
    QCOMPARE(items[2].animeId, 2);
    QCOMPARE(items[2].episode, 2);
    QVERIFY(items[0].id != items[1].id && items[1].id != items[2].id);
  }

  void removedItemStaysRemoved() {
    int id = 0;
    {
      anime::History history{nullptr};
      history.init();
      history.add(1, 1, 1000);
      history.add(1, 2, 2000);
      id = history.items().first().id;
      history.remove(id);
      QCOMPARE(history.items().size(), 1);
    }

    anime::History history{nullptr};
    history.init();
    QCOMPARE(history.items().size(), 1);
    QVERIFY(history.items().first().id != id);
  }

  void clearedHistoryStaysEmpty() {
    {
      anime::History history{nullptr};
      history.init();
      history.add(1, 1, 1000);
      history.clear();
      QVERIFY(history.items().isEmpty());
    }

    anime::History history{nullptr};
    history.init();
    QVERIFY(history.items().isEmpty());
  }

private:
  test::DataFolder dataFolder_;
  anime::Database db_{nullptr};
};

QTEST_GUILESS_MAIN(AnimeHistoryTest)
#include "anime_history_test.moc"
