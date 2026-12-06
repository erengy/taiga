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

#include "media/anime_season.hpp"

#include <QTest>
#include <chrono>

using anime::Season;
using enum anime::SeasonName;

namespace {

Season season(const anime::SeasonName name, const int year) {
  return Season{name, std::chrono::year{year}};
}

}  // namespace

class AnimeSeasonTest : public QObject {
  Q_OBJECT

private slots:
  void fromDate_data() {
    QTest::addColumn<QString>("date");
    QTest::addColumn<Season>("season");

    QTest::newRow("january") << "2024-01-15" << season(Winter, 2024);
    QTest::newRow("december") << "2023-12-01" << season(Winter, 2024);
    QTest::newRow("march") << "2024-03-01" << season(Spring, 2024);
    QTest::newRow("august") << "2024-08-31" << season(Summer, 2024);
    QTest::newRow("november") << "2024-11-30" << season(Fall, 2024);
    QTest::newRow("unknown month") << "2024-00-00" << season(Unknown, 2024);
    QTest::newRow("unknown") << "0000-00-00" << Season{};
  }

  void fromDate() {
    QFETCH(const QString, date);
    QFETCH(const Season, season);

    QCOMPARE(Season{FuzzyDate{date.toStdString()}}, season);
  }

  void isTrueOnlyWithNameAndYear() {
    QVERIFY(season(Spring, 2024));
    QVERIFY(!season(Unknown, 2024));
    QVERIFY(!season(Spring, 0));
  }

  void incrementCrossesYear() {
    auto value = season(Summer, 2023);
    QCOMPARE(++value, season(Fall, 2023));
    QCOMPARE(++value, season(Winter, 2024));
  }

  void decrementCrossesYear() {
    auto value = season(Spring, 2024);
    QCOMPARE(--value, season(Winter, 2024));
    QCOMPARE(--value, season(Fall, 2023));
  }

  void ordersUnknownPartsLast() {
    QVERIFY(season(Winter, 2024) < season(Spring, 2024));
    QVERIFY(season(Fall, 2023) < season(Winter, 2024));
    QVERIFY(season(Fall, 2024) < season(Unknown, 2024));
    QVERIFY(season(Fall, 2024) < season(Winter, 0));
  }
};

QTEST_APPLESS_MAIN(AnimeSeasonTest)
#include "anime_season_test.moc"
