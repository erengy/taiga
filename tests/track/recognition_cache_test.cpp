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

#include "track/recognition_cache.hpp"

#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_settings.hpp"
#include "track/recognition_normalize.hpp"
#include "utils/data_folder.hpp"

using track::recognition::cache;

namespace {

float weight(const int id, const std::string& title) {
  for (const auto& match : cache()->find(track::recognition::normalize(title))) {
    if (match.id == id) return match.weight;
  }
  return 0.0f;
}

}  // namespace

class RecognitionCacheTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
  }

  void initIndexesTitles() {
    anime::db()->updateItem(Anime{
        .id = 1,
        .dateStarted = FuzzyDate{"2009-04-05"},
        .titles = {.romaji = "Romaji",
                   .english = "English",
                   .japanese = "日本語",
                   .synonyms = {"Synonym"}},
    });
    anime::db()->updateSettings(anime::Settings{.id = 1, .synonyms = {"User title"}});
    cache()->clear();
    cache()->init();

    QCOMPARE(weight(1, "Romaji"), 1.0f);
    QCOMPARE(weight(1, "English"), 1.0f);
    QCOMPARE(weight(1, "日本語"), 1.0f);
    QCOMPARE(weight(1, "Romaji (2009)"), 0.5f);
    QCOMPARE(weight(1, "Synonym"), 0.5f);
    QCOMPARE(weight(1, "User title"), 2.0f);
  }

  void skipsYearInTitle() {
    anime::db()->updateItem(
        Anime{.id = 2, .dateStarted = FuzzyDate{"2009-04-05"}, .titles = {.romaji = "Title 2009"}});

    QCOMPARE(weight(2, "Title 2009"), 1.0f);
    QCOMPARE(weight(2, "Title 2009 (2009)"), 0.0f);
  }

  void followsDatabaseChanges() {
    anime::db()->updateItem(Anime{.id = 3, .titles = {.romaji = "Old"}});
    QCOMPARE(weight(3, "Old"), 1.0f);

    anime::db()->updateItem(Anime{.id = 3, .titles = {.romaji = "New"}});
    QCOMPARE(weight(3, "Old"), 0.0f);
    QCOMPARE(weight(3, "New"), 1.0f);

    anime::db()->updateSettings(anime::Settings{.id = 3, .synonyms = {"Mine"}});
    QCOMPARE(weight(3, "Mine"), 2.0f);
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(RecognitionCacheTest)
#include "recognition_cache_test.moc"
