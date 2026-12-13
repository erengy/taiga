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

#include "media/anime_utils.hpp"

#include <QDateTime>
#include <QTest>
#include <QTimeZone>
#include <chrono>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_settings.hpp"
#include "media/settings.hpp"
#include "utils/data_folder.hpp"

using anime::Status;
using anime::Type;

namespace {

// Dates are relative to today in Japan, where anime air
FuzzyDate daysFromToday(const int days) {
  const auto today = QDateTime::currentDateTime(QTimeZone{"Asia/Tokyo"}).date();
  return FuzzyDate{today.addDays(days).toStdSysDays()};
}

Anime makeAnime(const Type type, const FuzzyDate& dateStarted, const int episodeCount) {
  return Anime{.episodeCount = episodeCount, .type = type, .dateStarted = dateStarted};
}

}  // namespace

class AnimeUtilsTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
  }

  void airingStatus_data() {
    QTest::addColumn<Status>("status");
    QTest::addColumn<int>("startedDaysAgo");
    QTest::addColumn<int>("finishedDaysAgo");
    QTest::addColumn<Status>("result");

    constexpr int kNone = 0;
    QTest::newRow("finished by service")
        << Status::FinishedAiring << kNone << kNone << Status::FinishedAiring;
    QTest::newRow("no dates") << Status::Airing << kNone << kNone << Status::NotYetAired;
    QTest::newRow("started") << Status::Unknown << 30 << kNone << Status::Airing;
    QTest::newRow("not finished yet") << Status::Unknown << 30 << -30 << Status::Airing;
    QTest::newRow("finished") << Status::Unknown << 100 << 10 << Status::FinishedAiring;
    QTest::newRow("not started yet") << Status::Unknown << -10 << kNone << Status::NotYetAired;
  }

  void airingStatus() {
    QFETCH(const Status, status);
    QFETCH(const int, startedDaysAgo);
    QFETCH(const int, finishedDaysAgo);
    QFETCH(const Status, result);

    Anime item{.status = status};
    if (startedDaysAgo) item.dateStarted = daysFromToday(-startedDaysAgo);
    if (finishedDaysAgo) item.dateFinished = daysFromToday(-finishedDaysAgo);
    QCOMPARE(anime::airingStatus(item), result);
  }

  void isAiredYetTrustsService() {
    QVERIFY(anime::isAiredYet(Anime{.status = Status::Airing}));
    QVERIFY(!anime::isAiredYet(Anime{.status = Status::NotYetAired}));
    QVERIFY(anime::isAiredYet(Anime{.dateStarted = daysFromToday(-10)}));
  }

  void estimateEpisodeCount_data() {
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<int>("lastKnownEpisode");
    QTest::addColumn<int>("estimate");

    QTest::newRow("known") << 24 << 30 << 24;
    QTest::newRow("one cour") << 0 << 11 << 12;
    QTest::newRow("two cours") << 0 << 12 << 26;
    QTest::newRow("four cours") << 0 << 24 << 52;
    QTest::newRow("too long") << 0 << 50 << 0;
    QTest::newRow("unknown count") << anime::kUnknownEpisodeCount << 3 << 12;
  }

  void estimateEpisodeCount() {
    QFETCH(const int, episodeCount);
    QFETCH(const int, lastKnownEpisode);
    QFETCH(const int, estimate);

    QCOMPARE(anime::estimateEpisodeCount(Anime{.episodeCount = episodeCount}, lastKnownEpisode),
             estimate);
  }

  void estimateEpisodeLength() {
    QCOMPARE(anime::estimateEpisodeLength(Anime{.episodeLength = 30, .type = Type::Movie}), 30);
    QCOMPARE(anime::estimateEpisodeLength(Anime{.type = Type::Tv}), 24);
    QCOMPARE(anime::estimateEpisodeLength(Anime{.type = Type::Movie}), 90);
    QCOMPARE(anime::estimateEpisodeLength(Anime{.type = Type::Music}), 5);
  }

  void estimateLastAiredEpisodeNumber_data() {
    QTest::addColumn<Anime>("item");
    QTest::addColumn<int>("number");

    QTest::newRow("not tv") << makeAnime(Type::Ova, daysFromToday(-30), 0) << 0;
    QTest::newRow("no start date") << makeAnime(Type::Tv, FuzzyDate{}, 0) << 0;
    QTest::newRow("starts today") << makeAnime(Type::Tv, daysFromToday(0), 12) << 0;
    QTest::newRow("first day after start") << makeAnime(Type::Tv, daysFromToday(-1), 12) << 1;
    QTest::newRow("three weeks") << makeAnime(Type::Tv, daysFromToday(-22), 12) << 4;
    QTest::newRow("unknown count") << makeAnime(Type::Tv, daysFromToday(-22), 0) << 4;
    QTest::newRow("unknown count (-1)")
        << makeAnime(Type::Tv, daysFromToday(-22), anime::kUnknownEpisodeCount) << 4;
    QTest::newRow("all aired") << makeAnime(Type::Tv, daysFromToday(-200), 12) << 12;
    QTest::newRow("too long, count known") << makeAnime(Type::Tv, daysFromToday(-120), 24) << 0;
    QTest::newRow("too long, count unknown") << makeAnime(Type::Tv, daysFromToday(-120), 0) << 0;
    QTest::newRow("too long, count unknown (-1)")
        << makeAnime(Type::Tv, daysFromToday(-120), anime::kUnknownEpisodeCount) << 0;
  }

  void estimateLastAiredEpisodeNumber() {
    QFETCH(const Anime, item);
    QFETCH(const int, number);

    QCOMPARE(anime::estimateLastAiredEpisodeNumber(item), number);
  }

  void isNsfw() {
    QVERIFY(anime::isNsfw(Anime{.ageRating = anime::AgeRating::R18}));
    QVERIFY(anime::isNsfw(Anime{.genres = {"Hentai"}}));
    QVERIFY(!anime::isNsfw(Anime{.ageRating = anime::AgeRating::PG13, .genres = {"Hentai"}}));
    QVERIFY(!anime::isNsfw(Anime{.genres = {"Action"}}));
  }

  void isStale_data() {
    QTest::addColumn<Status>("status");
    QTest::addColumn<int>("modifiedHoursAgo");
    QTest::addColumn<bool>("stale");

    QTest::newRow("airing, recent") << Status::Airing << 0 << false;
    QTest::newRow("airing, old") << Status::Airing << 2 << true;
    QTest::newRow("finished, recent") << Status::FinishedAiring << 2 << false;
    QTest::newRow("finished, old") << Status::FinishedAiring << 24 * 8 << true;
  }

  void isStale() {
    QFETCH(const Status, status);
    QFETCH(const int, modifiedHoursAgo);
    QFETCH(const bool, stale);

    const std::chrono::hours modifiedAgo{modifiedHoursAgo};
    const Anime item{
        .lastModified = QDateTime::currentSecsSinceEpoch() -
                        std::chrono::duration_cast<std::chrono::seconds>(modifiedAgo).count(),
        .status = status,
        .score = 7.5f,
        .synopsis = "Synopsis",
        .genres = {"Action"},
    };
    QCOMPARE(anime::isStale(item), stale);
  }

  void isStaleWithMissingDetails() {
    const Anime item{
        .lastModified = QDateTime::currentSecsSinceEpoch(),
        .status = Status::FinishedAiring,
        .score = 7.5f,
        .synopsis = "Synopsis",
        .genres = {"Action"},
    };
    QVERIFY(!anime::isStale(item));

    auto neverModified = item;
    neverModified.lastModified = 0;
    QVERIFY(anime::isStale(neverModified));

    auto noSynopsis = item;
    noSynopsis.synopsis.clear();
    QVERIFY(anime::isStale(noSynopsis));

    auto noScore = item;
    noScore.score = anime::kUnknownScore;
    QVERIFY(anime::isStale(noScore));
  }

  void preferredTitle() {
    Anime item{.id = 1, .titles = {.romaji = "Romaji", .english = "English", .japanese = "日本語"}};

    anime::settings::setTitleLanguage(anime::TitleLanguage::Romaji);
    QCOMPARE(anime::preferredTitle(item), "Romaji");
    anime::settings::setTitleLanguage(anime::TitleLanguage::English);
    QCOMPARE(anime::preferredTitle(item), "English");
    anime::settings::setTitleLanguage(anime::TitleLanguage::Native);
    QCOMPARE(anime::preferredTitle(item), "日本語");

    item.titles.japanese.clear();
    QCOMPARE(anime::preferredTitle(item), "Romaji");

    anime::db()->updateSettings(anime::Settings{.id = 1, .displayTitle = "Display"});
    QCOMPARE(anime::preferredTitle(item), "Display");
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(AnimeUtilsTest)
#include "anime_utils_test.moc"
