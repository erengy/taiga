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

#include "track/episode.hpp"

#include <QTest>
#include <string>
#include <utility>
#include <vector>

using Range = std::pair<int, int>;

class EpisodeTest : public QObject {
  Q_OBJECT

private slots:
  void episodeNumberRange_data() {
    QTest::addColumn<std::vector<std::string>>("numbers");
    QTest::addColumn<Range>("range");

    QTest::newRow("number") << std::vector<std::string>{"12"} << Range{12, 12};
    QTest::newRow("range") << std::vector<std::string>{"1", "3"} << Range{1, 3};
    QTest::newRow("suffix") << std::vector<std::string>{"4a"} << Range{4, 4};
    QTest::newRow("fraction") << std::vector<std::string>{"7.5"} << Range{7, 7};
    QTest::newRow("no number") << std::vector<std::string>{"v2"} << Range{0, 0};
  }

  void episodeNumberRange() {
    QFETCH(const std::vector<std::string>, numbers);
    QFETCH(const Range, range);

    track::Episode episode;
    for (const auto& number : numbers) {
      episode.addElement(anitomy::ElementKind::Episode, number);
    }
    QCOMPARE(episode.episodeNumberRange(), range);
  }

  void noEpisodeNumber() {
    QCOMPARE(track::Episode{}.episodeNumberRange(), std::nullopt);
  }
};

QTEST_APPLESS_MAIN(EpisodeTest)
#include "episode_test.moc"
