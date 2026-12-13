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

#include "base/log.hpp"

#include <QFile>
#include <QLoggingCategory>
#include <QTemporaryDir>
#include <QTest>

class LogTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dir_.isValid());
    base::initLogging(path(), QtWarningMsg);
  }

  void init() {
    QFile::remove(path());
  }

  void writesMessages() {
    qWarning() << "Warning";
    qCritical() << "Critical";

    const auto lines = readLines();
    QCOMPARE(lines.size(), 2);
    QVERIFY(lines[0].contains("[warning] log_test.cpp:"));
    QVERIFY(lines[0].endsWith(" | Warning"));
    QVERIFY(lines[1].endsWith(" | Critical"));
  }

  void skipsLowerLevels() {
    qDebug() << "Debug";
    qInfo() << "Info";

    QVERIFY(readLines().isEmpty());
  }

  void skipsIgnoredQtWarnings() {
    const QLoggingCategory category{"qt.qpa.window"};
    qCWarning(category) << "setDarkBorderToWindow failed";
    qCWarning(category) << "Other";

    const auto lines = readLines();
    QCOMPARE(lines.size(), 1);
    QVERIFY(lines[0].endsWith(" | Other"));
  }

private:
  QString path() const {
    return dir_.filePath("taiga.log");
  }

  QByteArrayList readLines() const {
    QFile file{path()};
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    auto lines = file.readAll().split('\n');
    lines.removeAll(QByteArray{});
    return lines;
  }

  QTemporaryDir dir_;
};

QTEST_APPLESS_MAIN(LogTest)
#include "log_test.moc"
