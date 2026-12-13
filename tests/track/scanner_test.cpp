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

#include "track/scanner.hpp"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "track/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;

class ScannerTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    QVERIFY(library_.isValid());

    anime::db()->init();
    anime::db()->updateItem(Anime{.id = 1, .episodeCount = 12, .titles = {.romaji = "Title"}});
    anime::db()->updateItem(Anime{.id = 2, .episodeCount = 12, .titles = {.romaji = "Other"}});

    for (const auto& path : {
             u"Title/[Group] Title - 01-02 [1080p].mkv"_s,
             u"Title/[Group] Title - 03 [1080p].mkv"_s,
             u"Title/[Group] Title - 04 [1080p].ass"_s,
             u"Downloads/Other - 03.mkv"_s,
         }) {
      QVERIFY(createFile(path));
    }
  }

  void findEpisode_data() {
    QTest::addColumn<int>("animeId");
    QTest::addColumn<int>("number");
    QTest::addColumn<QString>("path");

    QTest::newRow("episode") << 1 << 3 << u"Title/[Group] Title - 03 [1080p].mkv"_s;
    QTest::newRow("within range") << 1 << 2 << u"Title/[Group] Title - 01-02 [1080p].mkv"_s;
    QTest::newRow("other anime") << 2 << 3 << u"Downloads/Other - 03.mkv"_s;
    QTest::newRow("not a video") << 1 << 4 << QString{};
    QTest::newRow("missing") << 1 << 5 << QString{};
    QTest::newRow("unknown anime") << 3 << 1 << QString{};
  }

  void findEpisode() {
    QFETCH(const int, animeId);
    QFETCH(const int, number);
    QFETCH(const QString, path);

    const auto found = track::findEpisode(library_.path(), animeId, number);
    QCOMPARE(found.value_or(QString{}), path.isEmpty() ? QString{} : library_.filePath(path));
  }

  void findFolder() {
    QCOMPARE(track::findFolder(library_.path(), 1), library_.filePath(u"Title"_s));
    QCOMPARE(track::findFolder(library_.path(), 2), std::nullopt);
  }

  void isInsideLibraryFolders_data() {
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("inside");

    QTest::newRow("inside") << u"C:/Anime/Title/01.mkv"_s << true;
    QTest::newRow("case") << u"c:/anime/Title/01.mkv"_s << true;
    QTest::newRow("backslashes") << u"C:\\Anime\\01.mkv"_s << true;
    QTest::newRow("second folder") << u"D:/Videos/01.mkv"_s << true;
    QTest::newRow("folder itself") << u"C:/Anime"_s << false;
    QTest::newRow("similar name") << u"C:/Anime2/01.mkv"_s << false;
    QTest::newRow("outside") << u"C:/Downloads/01.mkv"_s << false;
  }

  void isInsideLibraryFolders() {
    QFETCH(const QString, path);
    QFETCH(const bool, inside);

    track::settings::setLibraryFolders({"C:/Anime", "D:/Videos/"});
    QCOMPARE(track::isInsideLibraryFolders(path), inside);
  }

  void isInsideNoLibraryFolders() {
    track::settings::setLibraryFolders({});
    QVERIFY(!track::isInsideLibraryFolders(u"C:/Anime/01.mkv"_s));
  }

private:
  bool createFile(const QString& path) const {
    const auto filePath = library_.filePath(path);
    if (!QDir{}.mkpath(QFileInfo{filePath}.path())) return false;
    QFile file{filePath};
    return file.open(QIODevice::WriteOnly);
  }

  test::DataFolder dataFolder_;
  QTemporaryDir library_;
};

QTEST_GUILESS_MAIN(ScannerTest)
#include "scanner_test.moc"
