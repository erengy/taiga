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

#include "sync/kitsu/kitsu_parsers.hpp"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include "base/chrono.hpp"
#include "base/file.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"

using namespace Qt::Literals::StringLiterals;

namespace {

QJsonObject readJson(const QString& name) {
  const auto path = u"%1/kitsu/%2"_s.arg(TAIGA_TEST_DATA_DIR, name);
  return QJsonDocument::fromJson(base::readFile(path).toUtf8()).object();
}

}  // namespace

class KitsuParsersTest : public QObject {
  Q_OBJECT

private slots:
  void parseAgeRating_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::AgeRating>("ageRating");

    using anime::AgeRating;
    QTest::newRow("g") << "G" << AgeRating::G;
    QTest::newRow("pg") << "PG" << AgeRating::PG;
    QTest::newRow("r") << "R" << AgeRating::R17;
    QTest::newRow("r18") << "R18" << AgeRating::R18;
    QTest::newRow("lowercase") << "r18" << AgeRating::R18;
    QTest::newRow("unknown") << "" << AgeRating::Unknown;
  }

  void parseAgeRating() {
    QFETCH(const QString, value);
    QFETCH(const anime::AgeRating, ageRating);

    QCOMPARE(sync::kitsu::parseAgeRating(value), ageRating);
  }

  void parseStatus_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::Status>("status");

    using anime::Status;
    QTest::newRow("current") << "current" << Status::Airing;
    QTest::newRow("finished") << "finished" << Status::FinishedAiring;
    QTest::newRow("tba") << "tba" << Status::NotYetAired;
    QTest::newRow("unreleased") << "unreleased" << Status::NotYetAired;
    QTest::newRow("upcoming") << "upcoming" << Status::NotYetAired;
    QTest::newRow("unknown") << "" << Status::Unknown;
  }

  void parseStatus() {
    QFETCH(const QString, value);
    QFETCH(const anime::Status, status);

    QCOMPARE(sync::kitsu::parseStatus(value), status);
  }

  void parseType_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::Type>("type");

    using anime::Type;
    QTest::newRow("tv") << "TV" << Type::Tv;
    QTest::newRow("special") << "special" << Type::Special;
    QTest::newRow("ova") << "OVA" << Type::Ova;
    QTest::newRow("ona") << "ONA" << Type::Ona;
    QTest::newRow("movie") << "movie" << Type::Movie;
    QTest::newRow("music") << "music" << Type::Music;
    QTest::newRow("unknown") << "tv" << Type::Unknown;
  }

  void parseType() {
    QFETCH(const QString, value);
    QFETCH(const anime::Type, type);

    QCOMPARE(sync::kitsu::parseType(value), type);
  }

  void parseScore() {
    QCOMPARE(sync::kitsu::parseScore(u"88.27"_s), 8.827f);
    QCOMPARE(sync::kitsu::parseScore({}), 0.0f);
    QCOMPARE(sync::kitsu::fromScore(8.5f), 85.0f);
  }

  void listDates() {
    QCOMPARE(sync::kitsu::parseListDate(u"2023-01-02T00:00:00.000Z"_s), u"2023-01-02"_s);
    QVERIFY(sync::kitsu::parseListDate({}).isEmpty());
    QCOMPARE(sync::kitsu::fromListDate(u"2023-01-02"_s), u"2023-01-02T00:00:00.000Z"_s);
  }

  void parseListLastUpdated() {
    QCOMPARE(sync::kitsu::parseListLastUpdated(u"2023-11-14T22:13:20.000Z"_s), 1700000000);
    QCOMPARE(sync::kitsu::parseListLastUpdated({}), 0);
  }

  void listStatusRoundTrip() {
    using anime::list::Status;
    for (const auto status : {Status::Watching, Status::Completed, Status::OnHold, Status::Dropped,
                              Status::PlanToWatch}) {
      QCOMPARE(sync::kitsu::parseListStatus(sync::kitsu::fromListStatus(status)), status);
    }
    QCOMPARE(sync::kitsu::parseListStatus(u"planned"_s), Status::PlanToWatch);
    QCOMPARE(sync::kitsu::parseListStatus({}), Status::NotInList);
  }

  void parseAnime() {
    const auto root = readJson(u"anime.json"_s);
    const auto parsed = sync::kitsu::parseAnime(root["data"], root["included"].toArray());
    if (!parsed) QFAIL("Could not parse anime");
    const auto& item = *parsed;

    QCOMPARE(item.id, 3936);
    QVERIFY(item.lastModified > 0);
    QCOMPARE(item.episodeCount, 64);
    QCOMPARE(item.episodeLength, 24);
    QCOMPARE(item.ageRating, anime::AgeRating::R17);
    QCOMPARE(item.status, anime::Status::FinishedAiring);
    QCOMPARE(item.type, anime::Type::Tv);
    QCOMPARE(item.dateStarted, FuzzyDate{"2009-04-05"});
    QCOMPARE(item.dateFinished, FuzzyDate{"2010-07-04"});
    QCOMPARE(item.score, 8.827f);
    QCOMPARE(item.popularityRank, 12);
    QCOMPARE(item.imageUrl, "https://example.com/3936.jpg");
    QCOMPARE(item.slug, "fullmetal-alchemist-brotherhood");
    QCOMPARE(item.synopsis, "Synopsis");
    QCOMPARE(item.trailerId, "abc123");
    QCOMPARE(item.titles.romaji, "Hagane no Renkinjutsushi: Fullmetal Alchemist");
    QCOMPARE(item.titles.english, "Fullmetal Alchemist: Brotherhood");
    QCOMPARE(item.titles.japanese, "鋼の錬金術師 FULLMETAL ALCHEMIST");
    QCOMPARE(item.titles.synonyms, std::vector<std::string>{"FMA:B"});
    QCOMPARE(item.genres, (std::vector<std::string>{"Action", "Adventure"}));
    QCOMPARE(item.producers, std::vector<std::string>{"Aniplex"});
  }

  void parseAnimeFallsBackToCanonicalTitle() {
    const QJsonObject data{
        {"id", "1"},
        {"attributes", QJsonObject{{"canonicalTitle", "Canonical"}}},
    };
    const auto parsed = sync::kitsu::parseAnime(data);
    if (!parsed) QFAIL("Could not parse anime");
    const auto& item = *parsed;
    QCOMPARE(item.id, 1);
    QCOMPARE(item.titles.romaji, "Canonical");
  }

  void parseAnimeWithoutId() {
    QVERIFY(!sync::kitsu::parseAnime(QJsonObject{{"type", "anime"}}));
  }

  void parseListEntry() {
    const auto parsed = sync::kitsu::parseListEntry(readJson(u"library_entry.json"_s), 3936);
    if (!parsed) QFAIL("Could not parse list entry");
    const auto& entry = *parsed;

    QCOMPARE(entry.id, 12345678);
    QCOMPARE(entry.animeId, 3936);
    QCOMPARE(entry.watchedEpisodes, 64);
    QCOMPARE(entry.score, 85);
    QCOMPARE(entry.status, anime::list::Status::Completed);
    QVERIFY(entry.isPrivate);
    QCOMPARE(entry.rewatchedTimes, 2);
    QVERIFY(!entry.rewatching);
    QCOMPARE(entry.dateStarted, FuzzyDate{"2023-01-02"});
    QVERIFY(entry.dateCompleted.empty());
    QCOMPARE(entry.lastUpdated, 1700000000);
    QCOMPARE(entry.notes, "Notes");
  }

  void parseListEntryWithoutAnimeId() {
    QVERIFY(!sync::kitsu::parseListEntry(readJson(u"library_entry.json"_s), 0));
  }
};

QTEST_APPLESS_MAIN(KitsuParsersTest)
#include "kitsu_parsers_test.moc"
