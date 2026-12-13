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

#include "sync/anilist/anilist_ratings.hpp"

#include <QTest>

#include "sync/service.hpp"

using namespace Qt::Literals::StringLiterals;
using sync::anilist::RatingSystem;

class AniListRatingsTest : public QObject {
  Q_OBJECT

private slots:
  void ratingListMatchesFormat_data() {
    QTest::addColumn<RatingSystem>("ratingSystem");

    QTest::newRow("100 point") << RatingSystem::Point100;
    QTest::newRow("10 point decimal") << RatingSystem::Point10Decimal;
    QTest::newRow("10 point") << RatingSystem::Point10;
    QTest::newRow("5 star") << RatingSystem::Point5;
    QTest::newRow("3 point smiley") << RatingSystem::Point3;
  }

  void ratingListMatchesFormat() {
    QFETCH(const RatingSystem, ratingSystem);

    const auto ratings = sync::anilist::ratingList(ratingSystem);
    QVERIFY(!ratings.isEmpty());
    for (const auto& rating : ratings) {
      QCOMPARE(sync::anilist::formatRating(rating.value, ratingSystem), rating.text);
    }
  }

  void formatRating_data() {
    QTest::addColumn<RatingSystem>("ratingSystem");
    QTest::addColumn<int>("value");
    QTest::addColumn<QString>("text");

    QTest::newRow("100 point") << RatingSystem::Point100 << 73 << u"73"_s;
    QTest::newRow("10 point decimal") << RatingSystem::Point10Decimal << 73 << u"7.3"_s;
    QTest::newRow("10 point") << RatingSystem::Point10 << 79 << u"7"_s;
    QTest::newRow("5 star, none") << RatingSystem::Point5 << 0 << u"☆☆☆☆☆"_s;
    QTest::newRow("5 star, low") << RatingSystem::Point5 << 29 << u"★☆☆☆☆"_s;
    QTest::newRow("5 star, high") << RatingSystem::Point5 << 90 << u"★★★★★"_s;
    QTest::newRow("3 point, none") << RatingSystem::Point3 << 0 << u"No Score"_s;
    QTest::newRow("3 point, sad") << RatingSystem::Point3 << 35 << u":("_s;
    QTest::newRow("3 point, neutral") << RatingSystem::Point3 << 36 << u":|"_s;
    QTest::newRow("3 point, happy") << RatingSystem::Point3 << 61 << u":)"_s;
  }

  void formatRating() {
    QFETCH(const RatingSystem, ratingSystem);
    QFETCH(const int, value);
    QFETCH(const QString, text);

    QCOMPARE(sync::anilist::formatRating(value, ratingSystem), text);
  }

  void parseRatingSystem() {
    QCOMPARE(sync::anilist::parseRatingSystem(u"POINT_100"_s), RatingSystem::Point100);
    QCOMPARE(sync::anilist::parseRatingSystem(u"POINT_10_DECIMAL"_s), RatingSystem::Point10Decimal);
    QCOMPARE(sync::anilist::parseRatingSystem(u"POINT_3"_s), RatingSystem::Point3);
    QCOMPARE(sync::anilist::parseRatingSystem(u"point_5"_s), sync::anilist::kDefaultRatingSystem);
  }
};

QTEST_APPLESS_MAIN(AniListRatingsTest)
#include "anilist_ratings_test.moc"
