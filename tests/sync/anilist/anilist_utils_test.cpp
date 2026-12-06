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

#include "sync/anilist/anilist_utils.hpp"

#include <QJsonObject>
#include <QTest>

#include "base/chrono.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_season.hpp"
#include "sync/anilist/anilist_parsers.hpp"
#include "sync/search_params.hpp"

using namespace Qt::Literals::StringLiterals;

class AniListUtilsTest : public QObject {
  Q_OBJECT

private slots:
  void fuzzyDateRoundTrip() {
    const FuzzyDate date{"2024-05-00"};
    const auto json = sync::anilist::fromFuzzyDate(date);
    QCOMPARE(json["year"].toInt(), 2024);
    QCOMPARE(json["month"].toInt(), 5);
    QCOMPARE(json["day"].toInt(), 0);
    QCOMPARE(sync::anilist::parseFuzzyDate(json), date);
  }

  void listStatusRoundTrip() {
    using anime::list::Status;
    for (const auto status : {Status::Watching, Status::Completed, Status::OnHold, Status::Dropped,
                              Status::PlanToWatch}) {
      QCOMPARE(sync::anilist::parseListStatus(sync::anilist::fromListStatus(status)), status);
    }
  }

  void statusRoundTrip() {
    using anime::Status;
    for (const auto status : {Status::Airing, Status::FinishedAiring, Status::NotYetAired}) {
      QCOMPARE(sync::anilist::parseStatus(sync::anilist::fromStatus(status)), status);
    }
    QVERIFY(sync::anilist::fromStatus(Status::Unknown).isEmpty());
  }

  void typeRoundTrip() {
    using anime::Type;
    for (const auto type :
         {Type::Tv, Type::Ova, Type::Movie, Type::Special, Type::Ona, Type::Music}) {
      QCOMPARE(sync::anilist::parseType(sync::anilist::fromType(type)), type);
    }
    QVERIFY(sync::anilist::fromType(Type::Unknown).isEmpty());
  }

  void scoreRoundTrip() {
    QCOMPARE(sync::anilist::fromScore(sync::anilist::parseScore(85)), 85.0f);
  }

  void fromSearchParams_data() {
    QTest::addColumn<sync::SearchParams>("params");
    QTest::addColumn<QString>("sort");

    using sync::SearchSort;
    QTest::newRow("default") << sync::SearchParams{} << u"START_DATE"_s;
    QTest::newRow("text") << sync::SearchParams{.text = u"Text"_s, .sort = SearchSort::Score}
                          << u"SEARCH_MATCH"_s;
    QTest::newRow("ascending") << sync::SearchParams{.sort = SearchSort::Title}
                               << u"TITLE_ROMAJI"_s;
    QTest::newRow("descending") << sync::SearchParams{.sort = SearchSort::Score,
                                                      .sortOrder = Qt::DescendingOrder}
                                << u"SCORE_DESC"_s;
  }

  void fromSearchParams() {
    QFETCH(const sync::SearchParams, params);
    QFETCH(const QString, sort);

    QCOMPARE(sync::anilist::fromSearchParams(params), sort);
  }

  void fromSeasonName() {
    QCOMPARE(sync::anilist::fromSeasonName(anime::SeasonName::Winter), u"WINTER"_s);
    QCOMPARE(sync::anilist::fromSeasonName(anime::SeasonName::Fall), u"FALL"_s);
    QVERIFY(sync::anilist::fromSeasonName(anime::SeasonName::Unknown).isEmpty());
  }

  void animePageUrl() {
    QCOMPARE(sync::anilist::animePageUrl(5114), "https://anilist.co/anime/5114");
  }
};

QTEST_APPLESS_MAIN(AniListUtilsTest)
#include "anilist_utils_test.moc"
