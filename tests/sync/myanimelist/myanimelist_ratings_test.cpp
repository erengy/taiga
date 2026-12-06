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

#include "sync/myanimelist/myanimelist_ratings.hpp"

#include <QTest>

#include "sync/service.hpp"

using namespace Qt::Literals::StringLiterals;

class MyAnimeListRatingsTest : public QObject {
  Q_OBJECT

private slots:
  void ratingListMatchesFormat() {
    const auto ratings = sync::myanimelist::ratingList();
    QCOMPARE(ratings.size(), 11);
    for (const auto& rating : ratings) {
      QCOMPARE(sync::myanimelist::formatRating(rating.value), rating.text);
    }
  }

  void formatRatingRoundsDown() {
    QCOMPARE(sync::myanimelist::formatRating(85), u"(8) Very Good"_s);
    QCOMPARE(sync::myanimelist::formatRating(9), u"(0) No Score"_s);
  }
};

QTEST_APPLESS_MAIN(MyAnimeListRatingsTest)
#include "myanimelist_ratings_test.moc"
