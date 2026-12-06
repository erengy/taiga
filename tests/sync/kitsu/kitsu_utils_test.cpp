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

#include "sync/kitsu/kitsu_utils.hpp"

#include <QJsonObject>
#include <QTest>

#include "base/chrono.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_season.hpp"
#include "sync/kitsu/kitsu_parsers.hpp"
#include "sync/search_params.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::list::Field;

class KitsuUtilsTest : public QObject {
  Q_OBJECT

private slots:
  void buildLibraryEntryObject() {
    const anime::list::Entry entry{
        .id = 12345678,
        .animeId = 3936,
        .watchedEpisodes = 12,
        .score = 85,
        .status = anime::list::Status::Watching,
        .rewatchedTimes = 1,
        .rewatching = true,
        .dateStarted = FuzzyDate{"2023-01-02"},
        .notes = "Notes",
    };
    const anime::list::Fields dirty = Field::Episode | Field::Score | Field::Status |
                                      Field::Rewatching | Field::RewatchedTimes |
                                      Field::DateStarted | Field::DateCompleted | Field::Notes;

    const auto object = sync::kitsu::buildLibraryEntryObject(entry, dirty, u"42"_s);
    const auto data = object["data"];
    QCOMPARE(data["type"].toString(), u"libraryEntries"_s);
    QCOMPARE(data["id"].toString(), u"12345678"_s);
    QCOMPARE(data["relationships"]["anime"]["data"]["id"].toString(), u"3936"_s);
    QCOMPARE(data["relationships"]["user"]["data"]["id"].toString(), u"42"_s);

    const auto attributes = data["attributes"];
    QCOMPARE(attributes["progress"].toInt(), 12);
    QCOMPARE(attributes["ratingTwenty"].toInt(), 17);
    QCOMPARE(attributes["status"].toString(), u"current"_s);
    QVERIFY(attributes["reconsuming"].toBool());
    QCOMPARE(attributes["reconsumeCount"].toInt(), 1);
    QCOMPARE(attributes["startedAt"].toString(), u"2023-01-02T00:00:00.000Z"_s);
    QVERIFY(attributes["finishedAt"].isNull());
    QCOMPARE(attributes["notes"].toString(), u"Notes"_s);
  }

  void buildLibraryEntryObjectSendsOnlyDirtyFields() {
    const anime::list::Entry entry{.animeId = 3936, .watchedEpisodes = 12};

    const auto object =
        sync::kitsu::buildLibraryEntryObject(entry, Field::Episode | Field::Score, u"42"_s);
    const auto data = object["data"];
    QVERIFY(data["id"].isUndefined());

    const auto attributes = data["attributes"].toObject();
    QCOMPARE(attributes.keys(), (QStringList{u"progress"_s, u"ratingTwenty"_s}));
    QVERIFY(attributes["ratingTwenty"].isNull());
  }

  void pagingOffset_data() {
    QTest::addColumn<QString>("link");
    QTest::addColumn<std::optional<int>>("offset");

    QTest::newRow("encoded")
        << u"https://kitsu.app/api/edge/anime?page%5Blimit%5D=10&page%5Boffset%5D=10"_s
        << std::make_optional(10);
    QTest::newRow("unencoded")
        << u"https://kitsu.app/api/edge/anime?page[limit]=10&page[offset]=20"_s
        << std::make_optional(20);
    QTest::newRow("no offset") << u"https://kitsu.app/api/edge/anime?page[limit]=10"_s
                               << std::optional<int>{};
    QTest::newRow("invalid offset")
        << u"https://kitsu.app/api/edge/anime?page[offset]=x"_s << std::optional<int>{};
    QTest::newRow("no link") << QString{} << std::optional<int>{};
  }

  void pagingOffset() {
    QFETCH(const QString, link);
    QFETCH(const std::optional<int>, offset);

    const QJsonObject links{{"next", link}};
    QCOMPARE(sync::kitsu::pagingOffset(links, u"next"_s), offset);
  }

  void fromSearchParams_data() {
    QTest::addColumn<sync::SearchParams>("params");
    QTest::addColumn<QString>("sort");

    using sync::SearchSort;
    QTest::newRow("default") << sync::SearchParams{} << u"-user_count"_s;
    QTest::newRow("text") << sync::SearchParams{.text = u"Text"_s, .sort = SearchSort::Score}
                          << QString{};
    QTest::newRow("ascending") << sync::SearchParams{.sort = SearchSort::Title}
                               << u"canonicalTitle"_s;
    QTest::newRow("descending") << sync::SearchParams{.sort = SearchSort::StartDate,
                                                      .sortOrder = Qt::DescendingOrder}
                                << u"-startDate"_s;
  }

  void fromSearchParams() {
    QFETCH(const sync::SearchParams, params);
    QFETCH(const QString, sort);

    QCOMPARE(sync::kitsu::fromSearchParams(params), sort);
  }

  void statusAndTypeRoundTrip() {
    using anime::Status;
    QCOMPARE(sync::kitsu::parseStatus(sync::kitsu::fromStatus(Status::Airing)), Status::Airing);
    QCOMPARE(sync::kitsu::parseStatus(sync::kitsu::fromStatus(Status::FinishedAiring)),
             Status::FinishedAiring);
    QCOMPARE(sync::kitsu::fromStatus(Status::NotYetAired), u"tba,unreleased,upcoming"_s);

    using anime::Type;
    for (const auto type :
         {Type::Tv, Type::Ova, Type::Movie, Type::Special, Type::Ona, Type::Music}) {
      QCOMPARE(sync::kitsu::parseType(sync::kitsu::fromType(type)), type);
    }
  }

  void fromSeasonName() {
    QCOMPARE(sync::kitsu::fromSeasonName(anime::SeasonName::Spring), u"spring"_s);
    QVERIFY(sync::kitsu::fromSeasonName(anime::SeasonName::Unknown).isEmpty());
  }

  void animeFields() {
    QVERIFY(!sync::kitsu::animeFields(true).contains(u"synopsis"_s));
    QVERIFY(sync::kitsu::animeFields().contains(u"synopsis"_s));
  }

  void animePageUrl() {
    QCOMPARE(sync::kitsu::animePageUrl(3936), "https://kitsu.app/anime/3936");
  }
};

QTEST_APPLESS_MAIN(KitsuUtilsTest)
#include "kitsu_utils_test.moc"
