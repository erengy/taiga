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

#include "sync/anilist/anilist_parsers.hpp"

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
  const auto path = u"%1/anilist/%2"_s.arg(TAIGA_TEST_DATA_DIR, name);
  return QJsonDocument::fromJson(base::readFile(path).toUtf8()).object();
}

}  // namespace

class AniListParsersTest : public QObject {
  Q_OBJECT

private slots:
  void parseFuzzyDate() {
    const auto json = QJsonDocument::fromJson(R"({"year": 2024, "month": 5, "day": null})");
    QCOMPARE(sync::anilist::parseFuzzyDate(json.object()), FuzzyDate{"2024-05-00"});
    QVERIFY(sync::anilist::parseFuzzyDate(QJsonObject{}).empty());
  }

  void parseListStatus_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::list::Status>("status");

    using anime::list::Status;
    QTest::newRow("current") << "CURRENT" << Status::Watching;
    QTest::newRow("repeating") << "REPEATING" << Status::Watching;
    QTest::newRow("planning") << "PLANNING" << Status::PlanToWatch;
    QTest::newRow("completed") << "COMPLETED" << Status::Completed;
    QTest::newRow("dropped") << "DROPPED" << Status::Dropped;
    QTest::newRow("paused") << "PAUSED" << Status::OnHold;
    QTest::newRow("unknown") << "current" << Status::NotInList;
  }

  void parseListStatus() {
    QFETCH(const QString, value);
    QFETCH(const anime::list::Status, status);

    QCOMPARE(sync::anilist::parseListStatus(value), status);
  }

  void parseStatus_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::Status>("status");

    using anime::Status;
    QTest::newRow("finished") << "FINISHED" << Status::FinishedAiring;
    QTest::newRow("releasing") << "RELEASING" << Status::Airing;
    QTest::newRow("not yet released") << "NOT_YET_RELEASED" << Status::NotYetAired;
    QTest::newRow("cancelled") << "CANCELLED" << Status::NotYetAired;
    QTest::newRow("hiatus") << "HIATUS" << Status::Unknown;
  }

  void parseStatus() {
    QFETCH(const QString, value);
    QFETCH(const anime::Status, status);

    QCOMPARE(sync::anilist::parseStatus(value), status);
  }

  void parseType_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::Type>("type");

    using anime::Type;
    QTest::newRow("tv") << "TV" << Type::Tv;
    QTest::newRow("tv short") << "TV_SHORT" << Type::Tv;
    QTest::newRow("movie") << "MOVIE" << Type::Movie;
    QTest::newRow("special") << "SPECIAL" << Type::Special;
    QTest::newRow("ova") << "OVA" << Type::Ova;
    QTest::newRow("ona") << "ONA" << Type::Ona;
    QTest::newRow("music") << "MUSIC" << Type::Music;
    QTest::newRow("manga") << "MANGA" << Type::Unknown;
  }

  void parseType() {
    QFETCH(const QString, value);
    QFETCH(const anime::Type, type);

    QCOMPARE(sync::anilist::parseType(value), type);
  }

  void parseScore() {
    QCOMPARE(sync::anilist::parseScore(85), 8.5f);
    QCOMPARE(sync::anilist::parseScore(0), 0.0f);
  }

  void parseMedia() {
    const auto parsed = sync::anilist::parseMedia(readJson(u"list_entry.json"_s).value("media"));
    if (!parsed) QFAIL("Could not parse anime");
    const auto& item = *parsed;

    QCOMPARE(item.id, 5114);
    QVERIFY(item.lastModified > 0);
    QCOMPARE(item.episodeCount, 64);
    QCOMPARE(item.episodeLength, 24);
    QCOMPARE(item.ageRating, anime::AgeRating::Unknown);
    QCOMPARE(item.status, anime::Status::FinishedAiring);
    QCOMPARE(item.type, anime::Type::Tv);
    QCOMPARE(item.dateStarted, FuzzyDate{"2009-04-05"});
    QCOMPARE(item.dateFinished, FuzzyDate{"2010-07-04"});
    QCOMPARE(item.score, 9.0f);
    QCOMPARE(item.popularityRank, 1000);
    QCOMPARE(item.imageUrl, "https://example.com/5114.jpg");
    QCOMPARE(item.synopsis, "Synopsis");
    QCOMPARE(item.trailerId, "abc123");
    QCOMPARE(item.titles.romaji, "Hagane no Renkinjutsushi: FULLMETAL ALCHEMIST");
    QCOMPARE(item.titles.english, "Fullmetal Alchemist: Brotherhood");
    QCOMPARE(item.titles.japanese, "鋼の錬金術師 FULLMETAL ALCHEMIST");
    QCOMPARE(item.titles.synonyms, std::vector<std::string>{"FMA:B"});
    QCOMPARE(item.genres, (std::vector<std::string>{"Action", "Adventure"}));
    QCOMPARE(item.tags, std::vector<std::string>{"Alchemy"});
    QCOMPARE(item.studios, std::vector<std::string>{"Bones"});
    QCOMPARE(item.producers, std::vector<std::string>{"Aniplex"});
    QCOMPARE(item.lastAiredEpisode, 0);
    QCOMPARE(item.nextEpisodeTime, 0);
  }

  void parseAiringMedia() {
    const auto parsed = sync::anilist::parseMedia(readJson(u"media_airing.json"_s));
    if (!parsed) QFAIL("Could not parse anime");
    const auto& item = *parsed;

    QCOMPARE(item.ageRating, anime::AgeRating::R18);
    QCOMPARE(item.status, anime::Status::Airing);
    QCOMPARE(item.type, anime::Type::Ona);
    QCOMPARE(item.dateStarted, FuzzyDate{"2024-00-00"});
    QVERIFY(item.dateFinished.empty());
    QVERIFY(item.titles.english.empty());
    QVERIFY(item.titles.japanese.empty());
    QCOMPARE(item.titles.synonyms, std::vector<std::string>{"原題"});
    QVERIFY(item.trailerId.empty());
    QCOMPARE(item.lastAiredEpisode, 4);
    QCOMPARE(item.nextEpisodeTime, 1800000000);
  }

  void parseMediaWithoutId() {
    QVERIFY(!sync::anilist::parseMedia(QJsonObject{}));
  }

  void parseListEntry() {
    const auto parsed = sync::anilist::parseListEntry(readJson(u"list_entry.json"_s));
    if (!parsed) QFAIL("Could not parse list entry");
    const auto& entry = *parsed;

    QCOMPARE(entry.id, 123456);
    QCOMPARE(entry.animeId, 5114);
    QCOMPARE(entry.watchedEpisodes, 12);
    QCOMPARE(entry.score, 85);
    QCOMPARE(entry.status, anime::list::Status::Watching);
    QVERIFY(entry.isPrivate);
    QCOMPARE(entry.rewatchedTimes, 2);
    QVERIFY(entry.rewatching);
    QCOMPARE(entry.dateStarted, FuzzyDate{"2023-01-02"});
    QCOMPARE(entry.dateCompleted, FuzzyDate{"2023-03-00"});
    QCOMPARE(entry.lastUpdated, 1700000000);
    QCOMPARE(entry.notes, "Notes");
  }

  void parseListEntryWithoutMedia() {
    QVERIFY(!sync::anilist::parseListEntry(QJsonObject{{"id", 1}}));
  }
};

QTEST_APPLESS_MAIN(AniListParsersTest)
#include "anilist_parsers_test.moc"
