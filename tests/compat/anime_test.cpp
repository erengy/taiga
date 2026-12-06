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

#include "compat/anime.hpp"

#include <QTest>
#include <algorithm>

class AnimeTest : public QObject {
  Q_OBJECT

private slots:
  void readsAllFields() {
    const auto db = compat::v1::readAnimeDatabase(path(), "myanimelist");
    const auto it = std::ranges::find(db, 5114, &Anime::id);
    QVERIFY(it != db.end());
    const auto& anime = *it;

    QCOMPARE(anime.slug, "fullmetal-alchemist-brotherhood");
    QCOMPARE(anime.titles.romaji, "Fullmetal Alchemist: Brotherhood");
    QCOMPARE(anime.titles.english, "Fullmetal Alchemist: Brotherhood");
    QCOMPARE(anime.titles.japanese, "鋼の錬金術師 FULLMETAL ALCHEMIST");
    QCOMPARE(anime.titles.synonyms,
             (std::vector<std::string>{"Hagane no Renkinjutsushi: Fullmetal Alchemist", "FMA:B"}));
    QCOMPARE(anime.type, anime::Type::Tv);
    QCOMPARE(anime.status, anime::Status::FinishedAiring);
    QCOMPARE(anime.episodeCount, 64);
    QCOMPARE(anime.episodeLength, 24);
    QCOMPARE(anime.dateStarted, FuzzyDate{"2009-04-05"});
    QCOMPARE(anime.dateFinished, FuzzyDate{"2010-07-04"});
    QCOMPARE(anime.imageUrl, "https://example.com/5114.jpg");
    QCOMPARE(anime.trailerId, "abc123");
    QCOMPARE(anime.ageRating, anime::AgeRating::R17);
    QCOMPARE(anime.genres, (std::vector<std::string>{"Action", "Adventure", "Drama"}));
    QCOMPARE(anime.tags, (std::vector<std::string>{"Military", "Shounen"}));
    QCOMPARE(anime.producers, (std::vector<std::string>{"Aniplex", "Square Enix"}));
    QCOMPARE(anime.studios, (std::vector<std::string>{"Bones"}));
    QCOMPARE(anime.score, 9.1f);
    QCOMPARE(anime.popularityRank, 3);
    QCOMPARE(anime.synopsis, "Two brothers search for the <i>Philosopher's Stone</i>.");
    QCOMPARE(anime.lastAiredEpisode, 64);
    QCOMPARE(anime.lastModified, 1700000000);
  }

  void usesIdsFromService_data() {
    QTest::addColumn<QString>("service");
    QTest::addColumn<QList<int>>("ids");

    QTest::newRow("myanimelist") << "myanimelist" << QList<int>{5114, 1};
    QTest::newRow("anilist") << "anilist" << QList<int>{5114, 101, 102};
    QTest::newRow("kitsu") << "kitsu" << QList<int>{};
  }

  void usesIdsFromService() {
    QFETCH(const QString, service);
    QFETCH(const QList<int>, ids);

    const auto db = compat::v1::readAnimeDatabase(path(), service.toStdString());
    QList<int> actual;
    for (const auto& anime : db) actual.append(anime.id);
    QCOMPARE(actual, ids);
  }

  void missingFileIsEmpty() {
    QVERIFY(compat::v1::readAnimeDatabase(TAIGA_TEST_DATA_DIR "/missing.xml", "anilist").isEmpty());
  }

private:
  static std::string path() {
    return TAIGA_TEST_DATA_DIR "/v1/db/anime.xml";
  }
};

QTEST_APPLESS_MAIN(AnimeTest)
#include "anime_test.moc"
