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

#include "gui/models/anime_list_model.hpp"

#include <QAbstractItemModelTester>
#include <QApplication>
#include <QPalette>
#include <QSignalSpy>
#include <QTest>
#include <memory>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "media/settings.hpp"
#include "sync/queue.hpp"
#include "sync/settings.hpp"
#include "taiga/accounts.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using gui::AnimeListModel;

class AnimeListModelTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
    sync::queue()->init();
    sync::settings::setService("anilist");
    taiga::accounts()->setAnilistRatingSystem("POINT_100");
  }

  void init() {
    while (!anime::db()->entries().isEmpty()) {
      anime::db()->deleteEntry(anime::db()->entries().firstKey());
    }
    while (!anime::db()->items().isEmpty()) {
      anime::db()->deleteItem(anime::db()->items().firstKey());
    }
    sync::queue()->clear();
    anime::settings::setTitleLanguage(anime::TitleLanguage::Romaji);

    anime::db()->updateItem(Anime{
        .id = 1,
        .episodeLength = 24,
        .type = anime::Type::Tv,
        .dateStarted = FuzzyDate{"2009-04-05"},
        .score = 9.1f,
        .titles = {.romaji = "Hagane no Renkinjutsushi", .english = "Fullmetal Alchemist"},
    });
    anime::db()->updateItem(Anime{.id = 2, .titles = {.romaji = "Steins;Gate"}});
    anime::db()->updateEntry(ListEntry{
        .animeId = 1,
        .score = 85,
        .rewatchedTimes = 2,
        .dateStarted = FuzzyDate{"2023-01-02"},
        .dateCompleted = FuzzyDate{"2023-03-00"},
        .notes = "Notes",
    });

    model_ = std::make_unique<AnimeListModel>(nullptr);
    tester_ = std::make_unique<QAbstractItemModelTester>(model_.get());
  }

  void cleanup() {
    tester_.reset();
    model_.reset();
  }

  void display_data() {
    QTest::addColumn<int>("column");
    QTest::addColumn<QVariant>("text");

    QTest::newRow("title") << +AnimeListModel::ColumnTitle
                           << QVariant{u"Hagane no Renkinjutsushi"_s};
    QTest::newRow("duration") << +AnimeListModel::ColumnDuration << QVariant{u"24m"_s};
    QTest::newRow("rewatches") << +AnimeListModel::ColumnRewatches << QVariant{2};
    QTest::newRow("score") << +AnimeListModel::ColumnScore << QVariant{u"85"_s};
    QTest::newRow("average") << +AnimeListModel::ColumnAverage << QVariant{u"91%"_s};
    QTest::newRow("type") << +AnimeListModel::ColumnType << QVariant{u"TV"_s};
    QTest::newRow("season") << +AnimeListModel::ColumnSeason << QVariant{u"Spring 2009"_s};
    QTest::newRow("started") << +AnimeListModel::ColumnStarted << QVariant{u"02 Jan 2023"_s};
    QTest::newRow("completed") << +AnimeListModel::ColumnCompleted << QVariant{u"Mar 2023"_s};
    QTest::newRow("last updated") << +AnimeListModel::ColumnLastUpdated << QVariant{u"-"_s};
    QTest::newRow("notes") << +AnimeListModel::ColumnNotes << QVariant{u"Notes"_s};
  }

  void display() {
    QFETCH(const int, column);
    QFETCH(const QVariant, text);

    QCOMPARE(model_->index(row(1), column).data(), text);
  }

  void displayWithoutEntry() {
    QCOMPARE(model_->index(row(2), AnimeListModel::ColumnTitle).data(), u"Steins;Gate"_s);
    QCOMPARE(model_->index(row(2), AnimeListModel::ColumnSeason).data(), u"Unknown"_s);
    QVERIFY(!model_->index(row(2), AnimeListModel::ColumnScore).data().isValid());
    QVERIFY(!model_->index(row(2), AnimeListModel::ColumnStarted).data().isValid());
  }

  void unknownValuesAreDisabled() {
    const auto disabled =
        qApp->palette().color(QPalette::ColorGroup::Disabled, QPalette::ColorRole::Text);
    const auto color = [this](const int id, const int column) {
      return model_->index(row(id), column).data(Qt::ForegroundRole);
    };

    QCOMPARE(color(2, AnimeListModel::ColumnSeason), disabled);
    QCOMPARE(color(2, AnimeListModel::ColumnAverage), disabled);
    QVERIFY(!color(1, AnimeListModel::ColumnSeason).isValid());
    // A partial date is still shown
    QVERIFY(!color(1, AnimeListModel::ColumnCompleted).isValid());
  }

  void rowsFollowDatabase() {
    QCOMPARE(model_->rowCount(), 2);

    anime::db()->updateItem(Anime{.id = 3});
    QCOMPARE(model_->rowCount(), 3);
    QVERIFY(row(3) > -1);

    anime::db()->deleteItem(3);
    QCOMPARE(model_->rowCount(), 2);
    QCOMPARE(row(3), -1);
  }

  void entryChangesUpdateRow() {
    const QSignalSpy spy{model_.get(), &AnimeListModel::dataChanged};

    anime::db()->updateEntry(ListEntry{.animeId = 2, .score = 70});

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toModelIndex().row(), row(2));
    QCOMPARE(model_->index(row(2), AnimeListModel::ColumnScore).data(), u"70"_s);
  }

  void titleLanguageChangeUpdatesTitles() {
    const QSignalSpy spy{model_.get(), &AnimeListModel::dataChanged};

    anime::settings::setTitleLanguage(anime::TitleLanguage::English);

    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(model_->index(row(1), AnimeListModel::ColumnTitle).data(), u"Fullmetal Alchemist"_s);
  }

  void editScore() {
    const auto index = model_->index(row(1), AnimeListModel::ColumnScore);
    QVERIFY(index.flags() & Qt::ItemIsEditable);

    QVERIFY(model_->setData(index, 60, Qt::EditRole));

    const auto* entry = anime::db()->entry(1);
    QVERIFY(entry);
    QCOMPARE(entry->score, 60);
    QVERIFY(sync::queue()->hasItem(1));
  }

  void editOtherColumnsIsIgnored() {
    QVERIFY(!model_->setData(model_->index(row(1), AnimeListModel::ColumnNotes), u"Other"_s,
                             Qt::EditRole));
    QCOMPARE(anime::db()->entry(1)->notes, "Notes");
  }

private:
  int row(const int id) const {
    for (int row = 0; row < model_->rowCount(); ++row) {
      if (model_->getAnime(model_->index(row))->id == id) return row;
    }
    return -1;
  }

  test::DataFolder dataFolder_;
  std::unique_ptr<AnimeListModel> model_;
  std::unique_ptr<QAbstractItemModelTester> tester_;
};

QTEST_MAIN(AnimeListModelTest)
#include "anime_list_model_test.moc"
