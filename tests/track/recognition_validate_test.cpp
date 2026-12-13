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

#include "track/recognition_validate.hpp"

#include <QTest>

#include "media/anime.hpp"
#include "track/episode.hpp"
#include "track/recognition.hpp"

class RecognitionValidateTest : public QObject {
  Q_OBJECT

private slots:
  void isValidEpisodeType_data() {
    QTest::addColumn<QString>("type");
    QTest::addColumn<bool>("valid");

    QTest::newRow("none") << QString{} << true;
    QTest::newRow("ova") << "OVA" << true;
    QTest::newRow("opening") << "NCOP" << false;
    QTest::newRow("ending") << "ED" << false;
    QTest::newRow("preview") << "Preview" << false;
  }

  void isValidEpisodeType() {
    QFETCH(const QString, type);
    QFETCH(const bool, valid);

    track::Episode episode;
    if (!type.isEmpty()) episode.addElement(anitomy::ElementKind::Type, type.toStdString());
    QCOMPARE(track::recognition::isValidEpisodeType(episode), valid);
  }

  void isValidEpisodeNumber_data() {
    QTest::addColumn<QString>("fileName");
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<bool>("valid");

    QTest::newRow("unknown count") << "Title - 100.mkv" << 0 << true;
    QTest::newRow("unknown count (-1)") << "Title - 100.mkv" << anime::kUnknownEpisodeCount << true;
    QTest::newRow("within count") << "Title - 12.mkv" << 12 << true;
    QTest::newRow("over count") << "Title - 13.mkv" << 12 << false;
    QTest::newRow("range over count") << "Title - 11-13.mkv" << 12 << false;
    QTest::newRow("episode zero") << "Title - 00.mkv" << 12 << false;
    QTest::newRow("single episode") << "Title.mkv" << 1 << true;
    QTest::newRow("no number") << "Title.mkv" << 12 << false;
    QTest::newRow("batch") << "Title" << 12 << true;
  }

  void isValidEpisodeNumber() {
    QFETCH(const QString, fileName);
    QFETCH(const int, episodeCount);
    QFETCH(const bool, valid);

    const auto episode = track::recognition::parse(fileName.toStdString());
    const Anime item{.episodeCount = episodeCount};
    QCOMPARE(track::recognition::isValidEpisodeNumber(episode, item), valid);
  }
};

QTEST_APPLESS_MAIN(RecognitionValidateTest)
#include "recognition_validate_test.moc"
