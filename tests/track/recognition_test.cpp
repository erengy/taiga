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

#include "track/recognition.hpp"

#include <QTest>

#include "track/episode.hpp"

class RecognitionTest : public QObject {
  Q_OBJECT

private slots:
  void fractionalEpisodeIsMovedToTitle() {
    const auto episode = track::recognition::parse("[Group] Title - 07.5 [1080p].mkv");
    QCOMPARE(episode.element(anitomy::ElementKind::Title), "Title Episode 07.5");
    QVERIFY(!episode.contains(anitomy::ElementKind::Episode));
  }

  void wholeEpisodeStaysAnEpisode() {
    const auto episode = track::recognition::parse("[Group] Title - 07 [1080p].mkv");
    QCOMPARE(episode.element(anitomy::ElementKind::Title), "Title");
    QCOMPARE(episode.element(anitomy::ElementKind::Episode), "07");
  }
};

QTEST_APPLESS_MAIN(RecognitionTest)
#include "recognition_test.moc"
