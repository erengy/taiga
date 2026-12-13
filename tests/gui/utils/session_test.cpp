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

#include "gui/utils/session.hpp"

#include <QDate>
#include <QTest>

#include "gui/common/anime_list_view_base.hpp"
#include "gui/models/anime_list_model.hpp"
#include "gui/models/anime_list_proxy_model.hpp"
#include "media/anime.hpp"
#include "media/anime_season.hpp"
#include "utils/data_folder.hpp"

using gui::AnimeListModel;
using gui::ListViewMode;

class SessionTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
  }

  void defaults() {
    const gui::Session session;

    QCOMPARE(session.animeListSortColumn(), AnimeListModel::ColumnTitle);
    QCOMPARE(session.animeListSortOrder(), Qt::AscendingOrder);
    QCOMPARE(session.animeListSecondarySortColumn(), -1);
    QCOMPARE(session.animeListViewMode(), ListViewMode::List);
    QCOMPARE(session.searchListSortColumn(), AnimeListModel::ColumnAverage);
    QCOMPARE(session.searchListSortOrder(), Qt::DescendingOrder);
    QCOMPARE(session.searchListViewMode(), ListViewMode::Cards);
    QVERIFY(session.mainWindowGeometry().isEmpty());
    QVERIFY(!session.mainWindowTrayNoticeShown());

    const auto today = QDate::currentDate();
    const auto filters = session.searchListFilters();
    QCOMPARE(filters.year, today.year());
    QCOMPARE(filters.season, static_cast<int>(anime::Season{today.toStdSysDays()}.name));
    QCOMPARE(filters.type, static_cast<int>(anime::Type::Tv));
    QVERIFY(!filters.status);
  }

  void valuesAreSaved() {
    const QByteArray geometry{"\x01\x00\xff", 3};
    {
      const gui::Session session;
      session.setAnimeListSortColumn(AnimeListModel::ColumnScore);
      session.setAnimeListSortOrder(Qt::DescendingOrder);
      session.setAnimeListSecondarySortColumn(AnimeListModel::ColumnType);
      session.setAnimeListViewMode(ListViewMode::Cards);
      session.setSearchListViewMode(ListViewMode::List);
      session.setMainWindowGeometry(geometry);
      session.setMainWindowTrayNoticeShown(true);
    }

    const gui::Session session;
    QCOMPARE(session.animeListSortColumn(), AnimeListModel::ColumnScore);
    QCOMPARE(session.animeListSortOrder(), Qt::DescendingOrder);
    QCOMPARE(session.animeListSecondarySortColumn(), AnimeListModel::ColumnType);
    QCOMPARE(session.animeListViewMode(), ListViewMode::Cards);
    QCOMPARE(session.searchListViewMode(), ListViewMode::List);
    QCOMPARE(session.mainWindowGeometry(), geometry);
    QVERIFY(session.mainWindowTrayNoticeShown());
  }

  void searchFiltersAreSaved() {
    {
      const gui::Session session;
      session.setSearchListFilters({
          .year = 2009,
          .status = static_cast<int>(anime::Status::FinishedAiring),
          .listStatus = {.status = static_cast<int>(anime::list::Status::Watching)},
      });
    }

    const gui::Session session;
    const auto filters = session.searchListFilters();
    QCOMPARE(filters.year, 2009);
    QVERIFY(!filters.season);
    QVERIFY(!filters.type);
    QCOMPARE(filters.status, static_cast<int>(anime::Status::FinishedAiring));
    QCOMPARE(filters.listStatus.status, static_cast<int>(anime::list::Status::Watching));
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_MAIN(SessionTest)
#include "session_test.moc"
