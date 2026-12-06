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

#include "gui/utils/format.hpp"

#include <QDateTime>
#include <QTest>
#include <QTranslator>
#include <chrono>

#include "base/chrono.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_season.hpp"

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

class FormatTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    // Plurals come from the English translation, as in the app
    QVERIFY(translator_.load(QLocale{QLocale::English}, u"taiga"_s, u"_"_s, u":/i18n"_s));
    QCoreApplication::installTranslator(&translator_);
  }

  void numbers() {
    QCOMPARE(gui::formatNumber(12), u"12"_s);
    QCOMPARE(gui::formatNumber(0), u"-"_s);
    QCOMPARE(gui::formatNumber(-1, u"?"_s), u"?"_s);
    QCOMPARE(gui::formatEpisodeLength(24), u"24m"_s);
    QCOMPARE(gui::formatEpisodeLength(0), u"-"_s);
    QCOMPARE(gui::formatScore(8.27), u"82.7%"_s);
    QCOMPARE(gui::formatScore(9), u"90%"_s);
  }

  void episodeNumbers_data() {
    QTest::addColumn<std::vector<std::string>>("numbers");
    QTest::addColumn<QString>("text");

    QTest::newRow("none") << std::vector<std::string>{} << u"1"_s;
    QTest::newRow("single") << std::vector<std::string>{"05"} << u"5"_s;
    QTest::newRow("zero") << std::vector<std::string>{"0"} << u"0"_s;
    QTest::newRow("range") << std::vector<std::string>{"01", "02", "03"} << u"1-3"_s;
    QTest::newRow("same") << std::vector<std::string>{"2", "02"} << u"2"_s;
  }

  void episodeNumbers() {
    QFETCH(const std::vector<std::string>, numbers);
    QFETCH(const QString, text);

    QCOMPARE(gui::formatEpisodeNumbers(numbers), text);
  }

  void fuzzyDate_data() {
    QTest::addColumn<QString>("date");
    QTest::addColumn<QString>("text");

    QTest::newRow("full") << u"2009-04-05"_s << u"05 Apr 2009"_s;
    QTest::newRow("month") << u"2010-07-00"_s << u"Jul 2010"_s;
    QTest::newRow("year") << u"2027-00-00"_s << u"2027"_s;
    QTest::newRow("unknown") << QString{} << u"?"_s;
    QTest::newRow("no year") << u"0000-04-05"_s << u"?"_s;
    QTest::newRow("invalid") << u"2009-02-30"_s << u"?"_s;
  }

  void fuzzyDate() {
    QFETCH(const QString, date);
    QFETCH(const QString, text);

    QCOMPARE(gui::formatFuzzyDate(FuzzyDate{date.toStdString()}), text);
  }

  void fuzzyDateRange() {
    const FuzzyDate from{"2009-04-05"};
    const FuzzyDate to{"2010-07-04"};

    QCOMPARE(gui::formatFuzzyDateRange(from, to), u"05 Apr 2009 to 04 Jul 2010"_s);
    QCOMPARE(gui::formatFuzzyDateRange(from, from), u"05 Apr 2009"_s);
    QCOMPARE(gui::formatFuzzyDateRange(from, FuzzyDate{}), u"05 Apr 2009 to ?"_s);
    QCOMPARE(gui::formatFuzzyDateRange(FuzzyDate{}, FuzzyDate{}), u"?"_s);
  }

  void date() {
    QCOMPARE(gui::formatDate(QDate{2024, 5, 10}), u"10 May 2024"_s);
    QCOMPARE(gui::formatDate(QDate{}), u"?"_s);
    QCOMPARE(gui::formatDate(base::Date{}), u"?"_s);
  }

  void relativeTime_data() {
    QTest::addColumn<int>("secondsAgo");
    QTest::addColumn<QString>("text");

    constexpr int kMinute = 60;
    constexpr int kHour = 60 * kMinute;
    constexpr int kDay = 24 * kHour;

    QTest::newRow("moment") << 30 << u"a moment ago"_s;
    QTest::newRow("minute") << 100 << u"2 minutes ago"_s;
    QTest::newRow("minutes") << 10 * kMinute << u"10 minutes ago"_s;
    QTest::newRow("hour") << kHour << u"1 hour ago"_s;
    QTest::newRow("hours") << 5 * kHour << u"5 hours ago"_s;
    QTest::newRow("day") << kDay << u"1 day ago"_s;
    QTest::newRow("months") << 60 * kDay << u"2 months ago"_s;
    QTest::newRow("years") << 800 * kDay << u"2 years ago"_s;
    QTest::newRow("future") << -3 * kDay << u"in 3 days"_s;
  }

  void relativeTime() {
    QFETCH(const int, secondsAgo);
    QFETCH(const QString, text);

    // Away from unit boundaries, so that the time passing during the test doesn't matter
    const auto time = QDateTime::currentSecsSinceEpoch() - secondsAgo;
    QCOMPARE(gui::formatAsRelativeTime(time), text);
  }

  void relativeTimeUnknown() {
    QCOMPARE(gui::formatAsRelativeTime(0), u"Unknown"_s);
  }

  void duration() {
    QCOMPARE(gui::formatDuration(base::Duration{65s}), u"01:05"_s);
    QCOMPARE(gui::formatDuration(base::Duration{3h + 2min + 1s}), u"03:02:01"_s);
    QCOMPARE(gui::formatDuration(base::Duration{0s}), u"00:00"_s);
  }

  void transferProgress() {
    QCOMPARE(gui::formatTransferProgress(45, 100), u"45%"_s);
    QVERIFY(!gui::formatTransferProgress(1024, 0).endsWith(u'%'));
  }

  void season() {
    using anime::SeasonName;

    QCOMPARE(gui::formatSeason(anime::Season{SeasonName::Spring, std::chrono::year{2009}}),
             u"Spring 2009"_s);
    QCOMPARE(gui::formatSeason(anime::Season{SeasonName::Unknown, std::chrono::year{2009}}),
             u"2009"_s);
    QCOMPARE(gui::formatSeason(anime::Season{}), u"Unknown"_s);
  }

  void names() {
    QCOMPARE(gui::formatStatus(anime::Status::NotYetAired), u"Not yet aired"_s);
    QCOMPARE(gui::formatType(anime::Type::Tv), u"TV"_s);
    QCOMPARE(gui::formatListStatus(anime::list::Status::OnHold), u"Paused"_s);
    QCOMPARE(gui::formatListStatus(anime::list::Status::PlanToWatch), u"Planning"_s);
  }

private:
  QTranslator translator_;
};

QTEST_GUILESS_MAIN(FormatTest)
#include "format_test.moc"
