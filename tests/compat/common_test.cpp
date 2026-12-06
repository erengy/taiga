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

#include "compat/common.hpp"

#include <QString>
#include <QTest>

class CommonTest : public QObject {
  Q_OBJECT

private slots:
  void removeMetaElement() {
    QString str{"<?xml version=\"1.0\"?>\n<meta>\n<version>1.4.1</version>\n</meta>\n<library/>"};
    compat::v1::removeMetaElement(str);
    QCOMPARE(str, QString{"<?xml version=\"1.0\"?>\n\n<library/>"});
  }

  void removeInvalidCharacterReferences_data() {
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("output");

    QTest::newRow("control character") << "a&#03;b" << "ab";
    QTest::newRow("hexadecimal") << "a&#x1F;b" << "ab";
    QTest::newRow("tab and newlines") << "&#9;&#10;&#13;" << "&#9;&#10;&#13;";
    QTest::newRow("printable") << "&#65;&#x263A;" << "&#65;&#x263A;";
    QTest::newRow("entities") << "&amp;&lt;" << "&amp;&lt;";
    QTest::newRow("consecutive") << "&#01;&#02;x" << "x";
  }

  void removeInvalidCharacterReferences() {
    QFETCH(const QString, input);
    QFETCH(const QString, output);

    QString str = input;
    compat::v1::removeInvalidCharacterReferences(str);
    QCOMPARE(str, output);
  }
};

QTEST_APPLESS_MAIN(CommonTest)
#include "common_test.moc"
