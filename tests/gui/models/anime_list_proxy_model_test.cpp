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

#include "gui/models/anime_list_proxy_model.hpp"

#include <QAbstractItemModelTester>
#include <QTest>
#include <memory>

#include "gui/models/anime_list_model.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "media/anime_season.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::Type;
using anime::list::Status;
using gui::AnimeListModel;
using gui::AnimeListProxyModel;

namespace {

Anime makeAnime(const int id, const std::string& title, const Type type,
                const std::string& dateStarted, const float score) {
  return Anime{
      .id = id,
      .type = type,
      .dateStarted = FuzzyDate{dateStarted},
      .score = score,
      .titles = {.romaji = title},
  };
}

}  // namespace

class AnimeListProxyModelTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();

    auto fma = makeAnime(1, "Fullmetal Alchemist", Type::Tv, "2009-04-05", 9.1f);
    fma.status = anime::Status::FinishedAiring;
    fma.titles.synonyms = {"Hagane no Renkinjutsushi"};
    auto kimi = makeAnime(3, "Kimi no Na wa.", Type::Movie, "2016-08-26", 8.9f);
    kimi.titles.english = "Your Name.";
    auto frieren = makeAnime(4, "Sousou no Frieren", Type::Tv, "2023-09-29", 9.3f);
    frieren.status = anime::Status::Airing;
    auto adult = makeAnime(5, "Adult", Type::Ova, "2009-01-10", 0.0f);
    adult.ageRating = anime::AgeRating::R18;

    anime::db()->updateItems({
        fma,
        makeAnime(2, "Steins;Gate", Type::Tv, "2011-04-06", 9.0f),
        kimi,
        frieren,
        adult,
    });
    anime::db()->updateEntries({
        ListEntry{.animeId = 1, .score = 90, .status = Status::Completed},
        ListEntry{.animeId = 2, .score = 90, .status = Status::Watching},
        ListEntry{.animeId = 3, .status = Status::Completed, .pendingDelete = true},
    });
  }

  void init() {
    model_ = std::make_unique<AnimeListModel>(nullptr);
    proxy_ = std::make_unique<AnimeListProxyModel>(nullptr);
    proxy_->setSourceModel(model_.get());
    tester_ = std::make_unique<QAbstractItemModelTester>(proxy_.get());
    proxy_->sort(AnimeListModel::ColumnTitle);
  }

  void cleanup() {
    tester_.reset();
    proxy_.reset();
    model_.reset();
  }

  void noFilters() {
    QCOMPARE(titles(), (QStringList{u"Adult"_s, u"Fullmetal Alchemist"_s, u"Kimi no Na wa."_s,
                                    u"Sousou no Frieren"_s, u"Steins;Gate"_s}));
  }

  void filters_data() {
    QTest::addColumn<gui::AnimeListProxyModelFilter>("filter");
    QTest::addColumn<QStringList>("titles");

    using Filter = gui::AnimeListProxyModelFilter;
    using ListStatusFilter = gui::AnimeListStatusFilter;
    const auto status = [](const Status value) {
      return ListStatusFilter{.status = static_cast<int>(value)};
    };

    QTest::newRow("year") << Filter{.year = 2009}
                          << QStringList{u"Adult"_s, u"Fullmetal Alchemist"_s};
    QTest::newRow("season") << Filter{.season = static_cast<int>(anime::SeasonName::Spring)}
                            << QStringList{u"Fullmetal Alchemist"_s, u"Steins;Gate"_s};
    QTest::newRow("type") << Filter{.type = static_cast<int>(Type::Movie)}
                          << QStringList{u"Kimi no Na wa."_s};
    QTest::newRow("status") << Filter{.status = static_cast<int>(anime::Status::Airing)}
                            << QStringList{u"Sousou no Frieren"_s};
    QTest::newRow("list status") << Filter{.listStatus = status(Status::Watching)}
                                 << QStringList{u"Steins;Gate"_s};
    QTest::newRow("list status, pending delete")
        << Filter{.listStatus = status(Status::Completed)} << QStringList{u"Fullmetal Alchemist"_s};
    QTest::newRow("not in list") << Filter{.listStatus = status(Status::NotInList)}
                                 << QStringList{u"Adult"_s, u"Kimi no Na wa."_s,
                                                u"Sousou no Frieren"_s};
    QTest::newRow("in list") << Filter{.listStatus = {.status = 0, .anyStatus = true}}
                             << QStringList{u"Fullmetal Alchemist"_s, u"Steins;Gate"_s};
    QTest::newRow("synonym") << Filter{.text = u"hagane"_s}
                             << QStringList{u"Fullmetal Alchemist"_s};
    QTest::newRow("english title")
        << Filter{.text = u"YOUR NAME"_s} << QStringList{u"Kimi no Na wa."_s};
    QTest::newRow("combined") << Filter{.year = 2009, .type = static_cast<int>(Type::Tv)}
                              << QStringList{u"Fullmetal Alchemist"_s};
    QTest::newRow("no match") << Filter{.text = u"Gintama"_s} << QStringList{};
  }

  void filters() {
    QFETCH(const gui::AnimeListProxyModelFilter, filter);
    QFETCH(const QStringList, titles);

    proxy_->setFilters(filter);
    QCOMPARE(this->titles(), titles);
  }

  void nsfwHidden() {
    proxy_->setNsfwHidden(true);
    QVERIFY(!titles().contains(u"Adult"_s));
    proxy_->setNsfwHidden(false);
    QVERIFY(titles().contains(u"Adult"_s));
  }

  void sortsTiesByTitle() {
    proxy_->sort(AnimeListModel::ColumnScore, Qt::DescendingOrder);
    QCOMPARE(titles(), (QStringList{u"Fullmetal Alchemist"_s, u"Steins;Gate"_s, u"Adult"_s,
                                    u"Kimi no Na wa."_s, u"Sousou no Frieren"_s}));
  }

  void previousSortOrdersTies() {
    proxy_->sort(AnimeListModel::ColumnAverage, Qt::DescendingOrder);
    proxy_->sort(AnimeListModel::ColumnType, Qt::AscendingOrder);
    QCOMPARE(titles(), (QStringList{u"Sousou no Frieren"_s, u"Fullmetal Alchemist"_s,
                                    u"Steins;Gate"_s, u"Adult"_s, u"Kimi no Na wa."_s}));

    // Reversing the primary order keeps the secondary one
    proxy_->sort(AnimeListModel::ColumnType, Qt::DescendingOrder);
    QCOMPARE(titles(), (QStringList{u"Kimi no Na wa."_s, u"Adult"_s, u"Sousou no Frieren"_s,
                                    u"Fullmetal Alchemist"_s, u"Steins;Gate"_s}));
  }

  void followsDatabase() {
    proxy_->setFilters({.listStatus = {.status = 0, .anyStatus = true}});

    anime::db()->updateEntry(ListEntry{.animeId = 4, .status = Status::Watching});
    QVERIFY(titles().contains(u"Sousou no Frieren"_s));

    anime::db()->deleteEntry(4);
    QVERIFY(!titles().contains(u"Sousou no Frieren"_s));
  }

private:
  QStringList titles() const {
    QStringList titles;
    for (int row = 0; row < proxy_->rowCount(); ++row) {
      titles.append(proxy_->index(row, AnimeListModel::ColumnTitle).data().toString());
    }
    return titles;
  }

  test::DataFolder dataFolder_;
  std::unique_ptr<AnimeListModel> model_;
  std::unique_ptr<AnimeListProxyModel> proxy_;
  std::unique_ptr<QAbstractItemModelTester> tester_;
};

QTEST_MAIN(AnimeListProxyModelTest)
#include "anime_list_proxy_model_test.moc"
