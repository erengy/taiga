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

#include "base/string.hpp"

#include <QTest>

class StringTest : public QObject {
  Q_OBJECT

private slots:
  void compareStringsIgnoresCase() {
    QCOMPARE(compareStrings("Taiga", "TAIGA", Qt::CaseInsensitive), 0);
    QVERIFY(compareStrings("Taiga", "TAIGA", Qt::CaseSensitive) != 0);
  }

  void joinStringsUsesPlaceholderForEmptyList() {
    QCOMPARE(joinStrings({}), u"?"_s);
    QCOMPARE(joinStrings({}, u"-"_s), u"-"_s);
    QCOMPARE(joinStrings({"Action", "Drama"}), u"Action, Drama"_s);
  }

  void removeHtmlTagsKeepsText() {
    QString str = u"<b>Bold</b> and <i>italic</i><br>"_s;
    removeHtmlTags(str);
    QCOMPARE(str, u"Bold and italic"_s);
  }

  void removeHtmlTagsRemovesTagsWithAttributes() {
    QString str = u"Line<br />See <a href=\"https://anilist.co\">AniList</a>"_s;
    removeHtmlTags(str);
    QCOMPARE(str, u"LineSee AniList"_s);
  }

  void replaceWholeWordSkipsPartsOfWords() {
    QString str = u"the theory of the"_s;
    QCOMPARE(replaceWholeWord(str, u"the"_s, u"a"_s), u"a theory of a"_s);
  }

  void replaceWholeWordTreatsPunctuationAsBoundary() {
    QString str = u"Kimi & Boku, R&D"_s;
    QCOMPARE(replaceWholeWord(str, u"&"_s, u"and"_s), u"Kimi and Boku, R&D"_s);
  }

  void toInt_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<int>("number");
    QTest::addColumn<int>("leadingNumber");

    QTest::newRow("number") << "12" << 12 << 12;
    QTest::newRow("negative") << "-3" << -3 << -3;
    QTest::newRow("suffix") << "4a" << 0 << 4;
    QTest::newRow("fraction") << "7.5" << 0 << 7;
    QTest::newRow("prefix") << "v2" << 0 << 0;
    QTest::newRow("empty") << "" << 0 << 0;
  }

  void toInt() {
    QFETCH(const QString, value);
    QFETCH(const int, number);
    QFETCH(const int, leadingNumber);

    QCOMPARE(::toInt(value.toStdString()), number);
    QCOMPARE(toLeadingInt(value.toStdString()), leadingNumber);
  }

  void listConversionsRoundTrip() {
    const std::vector<std::string> vector{"Action", "Drama", "日常"};
    const QStringList list{u"Action"_s, u"Drama"_s, u"日常"_s};
    QCOMPARE(toStringList(vector), list);
    QCOMPARE(toVector(list), vector);
  }
};

QTEST_APPLESS_MAIN(StringTest)
#include "string_test.moc"
