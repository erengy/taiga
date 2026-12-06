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

#include "media/anime_list_utils.hpp"

#include <QTest>

#include "media/anime.hpp"
#include "media/anime_list.hpp"

class AnimeListUtilsTest : public QObject {
  Q_OBJECT

private slots:
  void getProgressRatio_data() {
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<int>("lastAiredEpisode");
    QTest::addColumn<int>("watched");
    QTest::addColumn<float>("ratio");

    QTest::newRow("known count") << 24 << 0 << 6 << 0.25f;
    QTest::newRow("watched more than count") << 12 << 0 << 15 << 1.0f;
    QTest::newRow("nothing watched") << 0 << 0 << 0 << 0.0f;
    QTest::newRow("estimated as 12") << 0 << 0 << 3 << 0.25f;
    QTest::newRow("estimated as 26") << 0 << 0 << 13 << 0.5f;
    QTest::newRow("estimated as 52") << 0 << 0 << 26 << 0.5f;
    QTest::newRow("estimated from last aired") << 0 << 20 << 13 << 0.5f;
    QTest::newRow("too long to estimate") << 0 << 100 << 50 << 0.4f;
    QTest::newRow("too long, caught up") << 0 << 0 << 60 << 0.8f;
    QTest::newRow("unknown count") << anime::kUnknownEpisodeCount << 0 << 3 << 0.25f;
  }

  void getProgressRatio() {
    QFETCH(const int, episodeCount);
    QFETCH(const int, lastAiredEpisode);
    QFETCH(const int, watched);
    QFETCH(const float, ratio);

    const Anime item{.episodeCount = episodeCount, .lastAiredEpisode = lastAiredEpisode};
    const ListEntry entry{.watchedEpisodes = watched};
    QCOMPARE(anime::list::getProgressRatio(&item, &entry), ratio);
  }

  void getProgressRatioWithoutItem() {
    const ListEntry entry{.watchedEpisodes = 3};
    QCOMPARE(anime::list::getProgressRatio(nullptr, &entry), 0.0f);
  }
};

QTEST_APPLESS_MAIN(AnimeListUtilsTest)
#include "anime_list_utils_test.moc"
