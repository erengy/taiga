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

#include "sync/kitsu/kitsu_ratings.hpp"

#include <QTest>

#include "sync/service.hpp"

using namespace Qt::Literals::StringLiterals;
using sync::kitsu::RatingSystem;

class KitsuRatingsTest : public QObject {
  Q_OBJECT

private slots:
  void ratingListMatchesFormat_data() {
    QTest::addColumn<RatingSystem>("ratingSystem");

    QTest::newRow("simple") << RatingSystem::Simple;
    QTest::newRow("regular") << RatingSystem::Regular;
    QTest::newRow("advanced") << RatingSystem::Advanced;
  }

  void ratingListMatchesFormat() {
    QFETCH(const RatingSystem, ratingSystem);

    const auto ratings = sync::kitsu::ratingList(ratingSystem);
    QVERIFY(!ratings.isEmpty());
    for (const auto& rating : ratings) {
      QCOMPARE(sync::kitsu::formatRating(rating.value, ratingSystem), rating.text);
    }
  }

  void formatRating_data() {
    QTest::addColumn<RatingSystem>("ratingSystem");
    QTest::addColumn<int>("value");
    QTest::addColumn<QString>("text");

    QTest::newRow("simple, none") << RatingSystem::Simple << 0 << u"-"_s;
    QTest::newRow("simple, awful") << RatingSystem::Simple << 25 << u"Awful"_s;
    QTest::newRow("simple, meh") << RatingSystem::Simple << 30 << u"Meh"_s;
    QTest::newRow("simple, great") << RatingSystem::Simple << 80 << u"Great"_s;
    QTest::newRow("regular, rounded down") << RatingSystem::Regular << 35 << u"★ 1.5"_s;
    QTest::newRow("advanced") << RatingSystem::Advanced << 85 << u"8.5"_s;
  }

  void formatRating() {
    QFETCH(const RatingSystem, ratingSystem);
    QFETCH(const int, value);
    QFETCH(const QString, text);

    QCOMPARE(sync::kitsu::formatRating(value, ratingSystem), text);
  }

  void listScoreRoundTrip() {
    for (int ratingTwenty = 0; ratingTwenty <= 20; ++ratingTwenty) {
      QCOMPARE(sync::kitsu::fromListScore(sync::kitsu::parseListScore(ratingTwenty)), ratingTwenty);
    }
    QCOMPARE(sync::kitsu::parseListScore(17), 85);
  }

  void parseRatingSystem() {
    QCOMPARE(sync::kitsu::parseRatingSystem(u"simple"_s), RatingSystem::Simple);
    QCOMPARE(sync::kitsu::parseRatingSystem(u"advanced"_s), RatingSystem::Advanced);
    QCOMPARE(sync::kitsu::parseRatingSystem({}), sync::kitsu::kDefaultRatingSystem);
  }
};

QTEST_APPLESS_MAIN(KitsuRatingsTest)
#include "kitsu_ratings_test.moc"
