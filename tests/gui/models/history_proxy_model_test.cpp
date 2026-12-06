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

#include "gui/models/history_proxy_model.hpp"

#include <QAbstractItemModelTester>
#include <QTest>

#include "gui/models/history_model.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using gui::HistoryModel;

class HistoryProxyModelTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
    anime::history()->init();

    anime::db()->updateItem(Anime{.id = 1, .titles = {.romaji = "b"}});
    anime::db()->updateItem(Anime{.id = 2, .titles = {.romaji = "A"}});
    anime::history()->add({
        {.animeId = 1, .episode = 2, .time = 2000},
        {.animeId = 2, .episode = 1, .time = 3000},
        {.animeId = 1, .episode = 1, .time = 1000},
        {.animeId = 3, .episode = 5, .time = 4000},
    });
  }

  void sort_data() {
    QTest::addColumn<int>("column");
    QTest::addColumn<QList<qint64>>("times");

    QTest::newRow("title") << +HistoryModel::ColumnTitle << QList<qint64>{4000, 3000, 2000, 1000};
    QTest::newRow("episode") << +HistoryModel::ColumnDetails
                             << QList<qint64>{3000, 1000, 2000, 4000};
    QTest::newRow("time") << +HistoryModel::ColumnModified << QList<qint64>{1000, 2000, 3000, 4000};
  }

  void sort() {
    QFETCH(const int, column);
    QFETCH(const QList<qint64>, times);

    HistoryModel model{nullptr};
    gui::HistoryProxyModel proxy{nullptr};
    proxy.setSourceModel(&model);
    const QAbstractItemModelTester tester{&proxy};

    proxy.sort(column);

    QList<qint64> sorted;
    for (int row = 0; row < proxy.rowCount(); ++row) {
      const auto source = proxy.mapToSource(proxy.index(row, 0));
      sorted.append(anime::history()->items().at(source.row()).time);
    }
    QCOMPARE(sorted, times);
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_MAIN(HistoryProxyModelTest)
#include "history_proxy_model_test.moc"
