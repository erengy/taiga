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

#include "sync/myanimelist/myanimelist_parsers.hpp"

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
  const auto path = u"%1/myanimelist/%2"_s.arg(TAIGA_TEST_DATA_DIR, name);
  return QJsonDocument::fromJson(base::readFile(path).toUtf8()).object();
}

}  // namespace

class MyAnimeListParsersTest : public QObject {
  Q_OBJECT

private slots:
  void parseAgeRating_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::AgeRating>("ageRating");

    using anime::AgeRating;
    QTest::newRow("g") << "g" << AgeRating::G;
    QTest::newRow("pg") << "pg" << AgeRating::PG;
    QTest::newRow("pg-13") << "pg_13" << AgeRating::PG13;
    QTest::newRow("r") << "r" << AgeRating::R17;
    QTest::newRow("r+") << "r+" << AgeRating::R17;
    QTest::newRow("rx") << "rx" << AgeRating::R18;
    QTest::newRow("unknown") << "" << AgeRating::Unknown;
  }

  void parseAgeRating() {
    QFETCH(const QString, value);
    QFETCH(const anime::AgeRating, ageRating);

    QCOMPARE(sync::myanimelist::parseAgeRating(value), ageRating);
  }

  void parseFuzzyDate_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<QString>("date");

    QTest::newRow("full") << "2017-10-23" << "2017-10-23";
    QTest::newRow("year and month") << "2017-10" << "2017-10-00";
    QTest::newRow("year") << "2017" << "2017-00-00";
    QTest::newRow("empty") << "" << "0000-00-00";
    QTest::newRow("invalid") << "17" << "0000-00-00";
  }

  void parseFuzzyDate() {
    QFETCH(const QString, value);
    QFETCH(const QString, date);

    QCOMPARE(sync::myanimelist::parseFuzzyDate(value).toString(), date.toStdString());
  }

  void parseEpisodeLength() {
    QCOMPARE(sync::myanimelist::parseEpisodeLength(1440), 24);
    QCOMPARE(sync::myanimelist::parseEpisodeLength(1439), 23);
    QCOMPARE(sync::myanimelist::parseEpisodeLength(0), 0);
  }

  void parseStatus_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::Status>("status");

    using anime::Status;
    QTest::newRow("airing") << "currently_airing" << Status::Airing;
    QTest::newRow("finished") << "finished_airing" << Status::FinishedAiring;
    QTest::newRow("not yet aired") << "not_yet_aired" << Status::NotYetAired;
    QTest::newRow("unknown") << "" << Status::Unknown;
  }

  void parseStatus() {
    QFETCH(const QString, value);
    QFETCH(const anime::Status, status);

    QCOMPARE(sync::myanimelist::parseStatus(value), status);
  }

  void parseType_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::Type>("type");

    using anime::Type;
    QTest::newRow("tv") << "tv" << Type::Tv;
    QTest::newRow("ova") << "ova" << Type::Ova;
    QTest::newRow("movie") << "movie" << Type::Movie;
    QTest::newRow("special") << "special" << Type::Special;
    QTest::newRow("ona") << "ona" << Type::Ona;
    QTest::newRow("music") << "music" << Type::Music;
    QTest::newRow("cm") << "cm" << Type::Special;
    QTest::newRow("pv") << "pv" << Type::Special;
    QTest::newRow("tv special") << "tv_special" << Type::Special;
    QTest::newRow("unknown") << "unknown" << Type::Unknown;
  }

  void parseType() {
    QFETCH(const QString, value);
    QFETCH(const anime::Type, type);

    QCOMPARE(sync::myanimelist::parseType(value), type);
  }

  void parseListLastUpdated() {
    QCOMPARE(sync::myanimelist::parseListLastUpdated(u"2023-11-14T22:13:20+00:00"_s), 1700000000);
    QCOMPARE(sync::myanimelist::parseListLastUpdated(u"2023-11-15T07:13:20+09:00"_s), 1700000000);
    QCOMPARE(sync::myanimelist::parseListLastUpdated({}), 0);
  }

  void parseListStatus_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<anime::list::Status>("status");

    using anime::list::Status;
    QTest::newRow("watching") << "watching" << Status::Watching;
    QTest::newRow("completed") << "completed" << Status::Completed;
    QTest::newRow("on hold") << "on_hold" << Status::OnHold;
    QTest::newRow("dropped") << "dropped" << Status::Dropped;
    QTest::newRow("plan to watch") << "plan_to_watch" << Status::PlanToWatch;
    QTest::newRow("unknown") << "" << Status::NotInList;
  }

  void parseListStatus() {
    QFETCH(const QString, value);
    QFETCH(const anime::list::Status, status);

    QCOMPARE(sync::myanimelist::parseListStatus(value), status);
  }

  void parseListScore() {
    QCOMPARE(sync::myanimelist::parseListScore(9), 90);
    QCOMPARE(sync::myanimelist::parseListScore(0), 0);
  }

  void parseAnime() {
    const auto parsed = sync::myanimelist::parseAnime(readJson(u"anime.json"_s).value("node"));
    if (!parsed) QFAIL("Could not parse anime");
    const auto& item = *parsed;

    QCOMPARE(item.id, 5114);
    QVERIFY(item.lastModified > 0);
    QCOMPARE(item.episodeCount, 64);
    QCOMPARE(item.episodeLength, 24);
    QCOMPARE(item.ageRating, anime::AgeRating::R17);
    QCOMPARE(item.status, anime::Status::FinishedAiring);
    QCOMPARE(item.type, anime::Type::Tv);
    QCOMPARE(item.dateStarted, FuzzyDate{"2009-04-05"});
    QCOMPARE(item.dateFinished, FuzzyDate{"2010-07-00"});
    QCOMPARE(item.score, 9.1f);
    QCOMPARE(item.popularityRank, 3);
    QCOMPARE(item.imageUrl, "https://example.com/5114l.jpg");
    QCOMPARE(item.synopsis, "Synopsis");
    QCOMPARE(item.titles.romaji, "Fullmetal Alchemist: Brotherhood");
    QCOMPARE(item.titles.english, "Fullmetal Alchemist: Brotherhood");
    QCOMPARE(item.titles.japanese, "鋼の錬金術師 FULLMETAL ALCHEMIST");
    QCOMPARE(item.titles.synonyms,
             std::vector<std::string>{"Hagane no Renkinjutsushi: Fullmetal Alchemist"});
    QCOMPARE(item.genres, (std::vector<std::string>{"Action", "Adventure"}));
    QCOMPARE(item.studios, std::vector<std::string>{"Bones"});
  }

  void parseAnimeWithoutId() {
    QVERIFY(!sync::myanimelist::parseAnime(QJsonObject{{"title", "Title"}}));
  }

  void parseListEntry() {
    const auto parsed =
        sync::myanimelist::parseListEntry(readJson(u"anime.json"_s).value("list_status"), 5114);
    if (!parsed) QFAIL("Could not parse list entry");
    const auto& entry = *parsed;

    QCOMPARE(entry.id, anime::list::kUnknownId);
    QCOMPARE(entry.animeId, 5114);
    QCOMPARE(entry.watchedEpisodes, 64);
    QCOMPARE(entry.score, 90);
    QCOMPARE(entry.status, anime::list::Status::Completed);
    QCOMPARE(entry.rewatchedTimes, 2);
    QVERIFY(entry.rewatching);
    QCOMPARE(entry.dateStarted, FuzzyDate{"2023-01-02"});
    QCOMPARE(entry.dateCompleted, FuzzyDate{"2023-00-00"});
    QCOMPARE(entry.lastUpdated, 1700000000);
    QCOMPARE(entry.notes, "Notes");
  }

  void parseListEntryWithoutAnimeId() {
    QVERIFY(!sync::myanimelist::parseListEntry(readJson(u"anime.json"_s).value("list_status"), 0));
  }
};

QTEST_APPLESS_MAIN(MyAnimeListParsersTest)
#include "myanimelist_parsers_test.moc"
