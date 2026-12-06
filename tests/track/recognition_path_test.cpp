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

#include "track/recognition_path.hpp"

#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

#include "track/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;

class RecognitionPathTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    QVERIFY(root_.isValid());
    QVERIFY(QDir{root_.path()}.mkpath(u"Library"_s));
    track::settings::setLibraryFolders({library().toStdString()});
  }

  void parseParentDirectories_data() {
    QTest::addColumn<QString>("folder");
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("season");

    QTest::newRow("title") << "Title" << "Title" << "";
    QTest::newRow("release name") << "[Group] Title [1080p]" << "Title" << "";
    QTest::newRow("season folder") << "Title/Season 2" << "Title" << "2";
    QTest::newRow("extras folder") << "Title/Extras" << "Title" << "";
    QTest::newRow("library folder") << "" << "" << "";
    QTest::newRow("downloads folder") << "Downloads" << "" << "";
    QTest::newRow("too deep") << "Title/Season 2/Extras" << "" << "";
  }

  void parseParentDirectories() {
    QFETCH(const QString, folder);
    QFETCH(const QString, title);
    QFETCH(const QString, season);

    const QDir dir{library() + u'/' + folder};
    QVERIFY(dir.mkpath(u"."_s));

    const QFileInfo info{dir.filePath(u"Episode 01.mkv"_s)};
    const auto pathInfo = track::recognition::parseParentDirectories(info);
    QCOMPARE(QString::fromStdString(pathInfo.title), title);
    QCOMPARE(QString::fromStdString(pathInfo.season), season);
  }

private:
  QString library() const {
    return root_.filePath(u"Library"_s);
  }

  test::DataFolder dataFolder_;
  QTemporaryDir root_;
};

QTEST_GUILESS_MAIN(RecognitionPathTest)
#include "recognition_path_test.moc"
