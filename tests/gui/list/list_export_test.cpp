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

#include "gui/list/list_export.hpp"

#include <QFile>
#include <QTest>

#include "base/file.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "media/settings.hpp"
#include "sync/queue.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::list::Status;

class ListExportTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
    sync::queue()->init();
    anime::settings::setTitleLanguage(anime::TitleLanguage::Romaji);

    anime::db()->updateItems({
        Anime{.id = 1, .episodeCount = 12, .type = anime::Type::Tv, .titles = {.romaji = "b"}},
        Anime{.id = 2, .titles = {.romaji = "A"}},
        Anime{.id = 3, .episodeCount = 1, .titles = {.romaji = "C"}},
        Anime{.id = 4, .titles = {.romaji = "Deleted"}},
    });
    anime::db()->updateEntries({
        ListEntry{.animeId = 1, .watchedEpisodes = 3, .score = 85, .status = Status::Watching},
        ListEntry{.animeId = 2, .watchedEpisodes = 5, .status = Status::Watching},
        ListEntry{.animeId = 3, .watchedEpisodes = 1, .status = Status::Completed},
        ListEntry{.animeId = 4, .status = Status::Completed, .pendingDelete = true},
        // Its anime isn't in the database
        ListEntry{.animeId = 5, .status = Status::Dropped},
    });
  }

  void markdown() {
    const auto path = u"%1/list.md"_s.arg(dataFolder_.path());
    QVERIFY(gui::exportAsMarkdown(path.toStdString()));

    // Line endings are the platform's
    QCOMPARE(base::readFile(path).remove(u'\r'),
             u"# Watching\n\n"
             u"- A (5/?)\n"
             u"- b (3/12)\n"
             u"\n"
             u"# Completed\n\n"
             u"- C (1/1)\n"_s);
  }

  void xml() {
    const auto path = u"%1/list.xml"_s.arg(dataFolder_.path());
    QVERIFY(gui::exportAsXml(path.toStdString()));

    const auto xml = base::readFile(path);
    QCOMPARE(xml.count(u"<anime>"_s), 3);
    QVERIFY(xml.contains(u"<user_total_anime>3</user_total_anime>"_s));
    QVERIFY(xml.contains(u"<user_total_watching>2</user_total_watching>"_s));
    QVERIFY(xml.contains(u"<user_total_dropped>0</user_total_dropped>"_s));
    QVERIFY(xml.contains(u"<series_title>b</series_title>"_s));
    QVERIFY(xml.contains(u"<series_type>TV</series_type>"_s));
    QVERIFY(xml.contains(u"<my_score>8</my_score>"_s));
    QVERIFY(xml.contains(u"<series_episodes>0</series_episodes>"_s));
    QVERIFY(!xml.contains(u"Deleted"_s));
  }

  void unwritablePathFails() {
    QVERIFY(!gui::exportAsMarkdown(u"%1/missing/list.md"_s.arg(dataFolder_.path()).toStdString()));
    QVERIFY(!gui::exportAsXml(u"%1/missing/list.xml"_s.arg(dataFolder_.path()).toStdString()));
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_MAIN(ListExportTest)
#include "list_export_test.moc"
