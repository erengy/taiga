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

#include "base/xml.hpp"

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

class XmlTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dir_.isValid());

    base::XmlFileWriter writer;
    QVERIFY(writer.open(fileName()));
    writer.writeStartDocument();
    writer.writeStartElement("library");
    writer.writeNumberElement("count", 2);
    writer.writeTextElement("title", "Title");
    writer.writeEndElement();
    writer.writeEndDocument();
  }

  void readElementFindsWrittenElements() {
    base::XmlFileReader reader;
    QVERIFY(reader.open(fileName()));
    QVERIFY(reader.readElement("library"));
    QVERIFY(reader.readElement("count"));
    QCOMPARE(reader.readElementText(), u"2"_s);
    QVERIFY(reader.readElement("title"));
    QCOMPARE(reader.readElementText(), u"Title"_s);
  }

  void readElementFailsForOtherName() {
    base::XmlFileReader reader;
    QVERIFY(reader.open(fileName()));
    QVERIFY(!reader.readElement("anime"));
  }

  void preprocessorChangesDataBeforeReading() {
    base::XmlFileReader reader;
    QVERIFY(reader.open(fileName(), [](QString& data) { data.replace("Title", "Changed"); }));
    QVERIFY(reader.readElement("library"));
    QVERIFY(reader.readElement("count"));
    reader.skipCurrentElement();
    QVERIFY(reader.readElement("title"));
    QCOMPARE(reader.readElementText(), u"Changed"_s);
  }

  void openFailsForMissingFile() {
    base::XmlFileReader reader;
    QVERIFY(!reader.open(dir_.filePath(u"missing.xml"_s)));
  }

private:
  QString fileName() const {
    return dir_.filePath(u"file.xml"_s);
  }

  QTemporaryDir dir_;
};

QTEST_APPLESS_MAIN(XmlTest)
#include "xml_test.moc"
