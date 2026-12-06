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

#include "base/chrono.hpp"

#include <QTest>
#include <chrono>
#include <string>

using namespace std::chrono_literals;

class ChronoTest : public QObject {
  Q_OBJECT

private slots:
  void durationConvertsUnits() {
    const Duration duration{90s};
    QCOMPARE(duration.seconds(), 90);
    QCOMPARE(duration.minutes(), 1.5f);

    const Duration week{std::chrono::weeks{1}};
    QCOMPARE(week.days(), 7.0f);
    QCOMPARE(week.hours(), 168.0f);
  }

  void fuzzyDateFromString_data() {
    QTest::addColumn<QString>("string");
    QTest::addColumn<int>("year");
    QTest::addColumn<int>("month");
    QTest::addColumn<int>("day");

    QTest::newRow("full") << "2024-03-15" << 2024 << 3 << 15;
    QTest::newRow("unknown day") << "2024-03-00" << 2024 << 3 << 0;
    QTest::newRow("unknown") << "0000-00-00" << 0 << 0 << 0;
    QTest::newRow("too short") << "2024-03" << 0 << 0 << 0;
    QTest::newRow("empty") << "" << 0 << 0 << 0;
  }

  void fuzzyDateFromString() {
    QFETCH(const QString, string);
    QFETCH(const int, year);
    QFETCH(const int, month);
    QFETCH(const int, day);

    const FuzzyDate date{string.toStdString()};
    QCOMPARE(date.year(), year);
    QCOMPARE(date.month(), month);
    QCOMPARE(date.day(), day);
  }

  void fuzzyDateToString() {
    QCOMPARE(FuzzyDate{"2024-03-15"}.toString(), "2024-03-15");
    QCOMPARE(FuzzyDate{"2024-03-00"}.toString(), "2024-03-00");
    QCOMPARE(FuzzyDate{}.toString(), "0000-00-00");
  }

  void fuzzyDateIsTrueOnlyWhenComplete() {
    QVERIFY(FuzzyDate{"2024-03-15"});
    QVERIFY(!FuzzyDate{"2024-03-00"});
    QVERIFY(!FuzzyDate{"2024-03-00"}.empty());
    QVERIFY(FuzzyDate{}.empty());
  }

  void fuzzyDateOrdersUnknownPartsLast() {
    QVERIFY(FuzzyDate{"2024-03-15"} < FuzzyDate{"2024-04-01"});
    QVERIFY(FuzzyDate{"2023-12-31"} < FuzzyDate{"2024-01-01"});
    QVERIFY(FuzzyDate{"2024-03-15"} < FuzzyDate{"2024-03-00"});
    QVERIFY(FuzzyDate{"2024-12-31"} < FuzzyDate{"2024-00-00"});
    QVERIFY(FuzzyDate{"2024-03-15"} < FuzzyDate{});
    QVERIFY(FuzzyDate{"2024-03-15"} == FuzzyDate{std::chrono::year{2024} / 3 / 15});
  }

  void fuzzyDateDifferenceIsInDays() {
    QCOMPARE(FuzzyDate{"2024-03-01"} - FuzzyDate{"2024-02-01"}, std::chrono::days{29});
    QCOMPARE(FuzzyDate{"2024-02-01"} - FuzzyDate{"2024-03-01"}, std::chrono::days{-29});
  }
};

QTEST_APPLESS_MAIN(ChronoTest)
#include "chrono_test.moc"
