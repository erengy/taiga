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

#include "sync/queue.hpp"

#include <QSignalSpy>
#include <QTest>

#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::list::Field;

class QueueTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    // The queue uses the database's connection
    db_.init();
  }

  void init() {
    sync::Queue queue{nullptr};
    queue.init();
    queue.clear();
  }

  void pushMergesFields() {
    sync::Queue queue{nullptr};
    queue.init();
    const QSignalSpy spy{&queue, &sync::Queue::changed};

    queue.push(1, Field::Episode);
    queue.push(1, Field::Score);
    queue.push(2, Field::Status);

    QCOMPARE(spy.count(), 3);
    QCOMPARE(queue.count(), 2);
    QVERIFY(queue.hasItem(1));
    QVERIFY(queue.hasItem(2));
    QCOMPARE(queue.currentItem()->animeId, 1);
    QCOMPARE(queue.currentItem()->dirty, Field::Episode | Field::Score);
  }

  void pushWhileUnauthenticated() {
    sync::Queue queue{nullptr};
    queue.init();
    const QSignalSpy spy{&queue, &sync::Queue::queuedWhileUnauthenticated};

    queue.push(1, Field::Episode);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), 1);
  }

  void pushDeleteReplacesFields() {
    sync::Queue queue{nullptr};
    queue.init();

    queue.push(1, Field::Episode);
    queue.pushDelete(1);

    QCOMPARE(queue.count(), 1);
    QVERIFY(!queue.currentItem()->dirty);
  }

  void pop() {
    sync::Queue queue{nullptr};
    queue.init();

    queue.push(1, Field::Episode);
    queue.push(2, Field::Episode);
    queue.pop(1);
    queue.pop(3);

    QCOMPARE(queue.count(), 1);
    QVERIFY(!queue.hasItem(1));
    QCOMPARE(queue.currentItem()->animeId, 2);
  }

  void itemsSurviveReload() {
    {
      sync::Queue queue{nullptr};
      queue.init();
      queue.push(1, Field::Episode | Field::Notes);
      queue.push(2, Field::Score);
      queue.pop(2);
    }

    sync::Queue queue{nullptr};
    queue.init();
    QCOMPARE(queue.count(), 1);
    const auto* item = queue.currentItem();
    QCOMPARE(item->animeId, 1);
    QCOMPARE(item->dirty, Field::Episode | Field::Notes);
    QVERIFY(item->time > 0);
    QCOMPARE(item->retryCount, 0);
    QVERIFY(item->lastError.empty());
  }

  void completeWithoutProcessingIsIgnored() {
    sync::Queue queue{nullptr};
    queue.init();
    queue.push(1, Field::Episode);

    queue.complete(true);
    queue.complete(false, u"Error"_s);

    QCOMPARE(queue.count(), 1);
    QCOMPARE(queue.currentItem()->retryCount, 0);
  }

  void clear() {
    sync::Queue queue{nullptr};
    queue.init();
    queue.push(1, Field::Episode);
    queue.clear();
    QCOMPARE(queue.count(), 0);
    QCOMPARE(queue.currentItem(), nullptr);

    sync::Queue reloaded{nullptr};
    reloaded.init();
    QCOMPARE(reloaded.count(), 0);
  }

private:
  test::DataFolder dataFolder_;
  anime::Database db_{nullptr};
};

QTEST_GUILESS_MAIN(QueueTest)
#include "queue_test.moc"
