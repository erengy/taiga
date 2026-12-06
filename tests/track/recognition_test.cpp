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

#include "track/recognition.hpp"

#include <QFile>
#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_settings.hpp"
#include "sync/settings.hpp"
#include "track/episode.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;

class RecognitionTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());

    // Relations are read once, on first use
    QFile relations{dataFolder_.path() + u"/anime-relations.txt"_s};
    QVERIFY(relations.open(QIODevice::WriteOnly));
    relations.write(
        "::meta\n"
        "- version: 1.3.0\n"
        "- last_modified: 2026-01-01\n"
        "::rules\n"
        "- 10|10|10:13-24 -> 20|20|20:1-12\n");
    relations.close();
    sync::settings::setService("anilist");

    anime::db()->init();
    anime::db()->updateItems({
        Anime{.id = 10, .episodeCount = 12, .titles = {.romaji = "Series"}},
        Anime{.id = 20, .episodeCount = 12, .titles = {.romaji = "Series 2nd Season"}},
        Anime{
            .id = 30,
            .episodeCount = 24,
            .dateStarted = FuzzyDate{"2020-04-01"},
            .titles = {.romaji = "Title", .english = "English Title", .synonyms = {"Alt"}},
        },
        Anime{.id = 40, .episodeCount = 1, .titles = {.romaji = "Movie"}},
    });
  }

  void identify_data() {
    QTest::addColumn<QString>("fileName");
    QTest::addColumn<int>("id");

    QTest::newRow("romaji title") << "[Group] Series - 03 [1080p].mkv" << 10;
    QTest::newRow("english title") << "English Title - 01.mkv" << 30;
    QTest::newRow("synonym") << "Alt - 01.mkv" << 30;
    QTest::newRow("movie without number") << "Movie.mkv" << 40;
    QTest::newRow("unknown title") << "Unknown - 01.mkv" << anime::kUnknownId;
    QTest::newRow("over count") << "Series - 30.mkv" << anime::kUnknownId;
    QTest::newRow("opening") << "Series - NCOP.mkv" << anime::kUnknownId;
  }

  void identify() {
    QFETCH(const QString, fileName);
    QFETCH(const int, id);

    auto episode = track::recognition::parse(fileName.toStdString());
    QCOMPARE(track::recognition::identify(episode), id);
  }

  void identifyNormalizedTitle() {
    track::Episode episode;
    episode.addElement(anitomy::ElementKind::Title, "SERIES II");
    episode.addElement(anitomy::ElementKind::Episode, "3");
    QCOMPARE(track::recognition::identify(episode), 20);
  }

  void identifyTitleWithYear() {
    track::Episode episode;
    episode.addElement(anitomy::ElementKind::Title, "Title (2020)");
    episode.addElement(anitomy::ElementKind::Episode, "1");
    QCOMPARE(track::recognition::identify(episode), 30);
  }

  void identifyRedirects() {
    auto episode = track::recognition::parse("[Group] Series - 15 [1080p].mkv");
    QCOMPARE(track::recognition::identify(episode), 20);
    QCOMPARE(episode.episodeNumberRange(), std::make_pair(3, 3));
  }

  void identifyUserSynonym() {
    auto episode = track::recognition::parse("Custom Title - 01.mkv");
    QCOMPARE(track::recognition::identify(episode), anime::kUnknownId);

    anime::db()->updateSettings(anime::Settings{.id = 30, .synonyms = {"Custom Title"}});
    QCOMPARE(track::recognition::identify(episode), 30);
  }

  void identifyPrefersUserSynonym() {
    anime::db()->updateSettings(anime::Settings{.id = 20, .synonyms = {"Series"}});
    auto episode = track::recognition::parse("Series - 03.mkv");
    QCOMPARE(track::recognition::identify(episode), 20);
    anime::db()->updateSettings(anime::Settings{.id = 20});
  }

  void identifyFollowsUpdatedTitles() {
    anime::db()->updateItem(Anime{.id = 40, .episodeCount = 1, .titles = {.romaji = "Film"}});

    auto film = track::recognition::parse("Film.mkv");
    QCOMPARE(track::recognition::identify(film), 40);
    auto movie = track::recognition::parse("Movie.mkv");
    QCOMPARE(track::recognition::identify(movie), anime::kUnknownId);
  }

  void identifySkipsDeletedAnime() {
    anime::db()->deleteItem(10);
    auto episode = track::recognition::parse("Series - 03.mkv");
    QCOMPARE(track::recognition::identify(episode), anime::kUnknownId);
  }

  void fractionalEpisodeIsMovedToTitle() {
    const auto episode = track::recognition::parse("[Group] Title - 07.5 [1080p].mkv");
    QCOMPARE(episode.element(anitomy::ElementKind::Title), "Title Episode 07.5");
    QVERIFY(!episode.contains(anitomy::ElementKind::Episode));
  }

  void wholeEpisodeStaysAnEpisode() {
    const auto episode = track::recognition::parse("[Group] Title - 07 [1080p].mkv");
    QCOMPARE(episode.element(anitomy::ElementKind::Title), "Title");
    QCOMPARE(episode.element(anitomy::ElementKind::Episode), "07");
  }

  void isVideoFile() {
    QVERIFY(track::recognition::isVideoFile(track::recognition::parse("Title - 01.mkv")));
    QVERIFY(!track::recognition::isVideoFile(track::recognition::parse("Title - 01.ass")));
    QVERIFY(!track::recognition::isVideoFile(track::recognition::parse("Title - 01")));
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(RecognitionTest)
#include "recognition_test.moc"
