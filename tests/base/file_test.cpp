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

#include "base/file.hpp"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

class FileTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dir_.isValid());
  }

  void readFileReturnsContents() {
    const auto path = createFile(u"file.txt"_s, "Contents");
    QCOMPARE(base::readFile(path), u"Contents"_s);
  }

  void readFileReturnsEmptyForMissingFile() {
    QCOMPARE(base::readFile(dir_.filePath(u"missing.txt"_s)), QString{});
  }

  void isExecutableFile_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<bool>("executable");

    QTest::newRow("text") << "file.txt" << false;
    QTest::newRow("video") << "file.mkv" << false;
    QTest::newRow("program") << "file.exe" << true;
    QTest::newRow("script") << "file.BAT" << true;
    QTest::newRow("shortcut") << "file.url" << true;
  }

  void isExecutableFile() {
    QFETCH(const QString, name);
    QFETCH(const bool, executable);

    QCOMPARE(base::isExecutableFile(createFile(name, {})), executable);
  }

  void isExecutableFileIsFalseForMissingFileAndFolder() {
    QVERIFY(!base::isExecutableFile(dir_.filePath(u"missing.exe"_s)));
    QVERIFY(QDir{dir_.path()}.mkdir(u"folder.exe"_s));
    QVERIFY(!base::isExecutableFile(dir_.filePath(u"folder.exe"_s)));
  }

private:
  QString createFile(const QString& name, const QByteArray& contents) const {
    const auto path = dir_.filePath(name);
    QFile file{path};
    if (file.open(QFile::WriteOnly)) file.write(contents);
    return path;
  }

  QTemporaryDir dir_;
};

QTEST_APPLESS_MAIN(FileTest)
#include "file_test.moc"
