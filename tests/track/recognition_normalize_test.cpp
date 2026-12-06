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

#include "track/recognition_normalize.hpp"

#include <QTest>

using namespace Qt::Literals::StringLiterals;

class RecognitionNormalizeTest : public QObject {
  Q_OBJECT

private slots:
  void normalize_data() {
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("expected");

    // clang-format off
    QTest::newRow("case and punctuation") << u"Fullmetal Alchemist: Brotherhood"_s << u"fullmetalalchemistbrotherhood"_s;
    QTest::newRow("article")              << u"THE iDOLM@STER"_s                   << u"idolmaster"_s;
    QTest::newRow("multiplication sign")  << u"Tasogare Otome × Amnesia"_s         << u"tasogareotomexamnesia"_s;
    QTest::newRow("macron")               << u"Shōjo Kakumei Utena"_s              << u"shoujokakumeiutena"_s;
    QTest::newRow("romanization")         << u"Kaguya-sama wa Kokurasetai"_s       << u"kaguyasamahakokurasetai"_s;
    QTest::newRow("roman number")         << u"Gintama II"_s                       << u"gintama2"_s;
    QTest::newRow("ordinal number")       << u"Black Lagoon: The Second Barrage"_s << u"blacklagoon2ndbarrage"_s;
    QTest::newRow("season number")        << u"Shingeki no Kyojin Season 2"_s      << u"shingekinokyojin2"_s;
    QTest::newRow("ordinal season")       << u"Shingeki no Kyojin 3rd Season"_s    << u"shingekinokyojin3"_s;
    QTest::newRow("ova")                  << u"Hellsing OAV"_s                     << u"hellsingova"_s;
    QTest::newRow("special")              << u"Clannad Special"_s                  << u"clannadsp"_s;
    QTest::newRow("tv")                   << u"Clannad (TV)"_s                     << u"clannad"_s;
    // clang-format on
  }

  void normalize() {
    QFETCH(const QString, title);
    QFETCH(const QString, expected);

    QCOMPARE(QString::fromStdString(track::recognition::normalize(title.toStdString())), expected);
  }
};

QTEST_APPLESS_MAIN(RecognitionNormalizeTest)
#include "recognition_normalize_test.moc"
