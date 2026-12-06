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

#include "share/event.hpp"

#include <QDateTime>
#include <QJsonObject>
#include <QTest>
#include <QTimeZone>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "sync/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using share::Event;
using share::EventType;

class EventTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    sync::settings::setService("anilist");
    anime::db()->init();
    anime::db()->updateItems({
        Anime{
            .id = 1,
            .episodeCount = 12,
            .imageUrl = "https://example.com/1.jpg",
            .titles = {.romaji = "Title"},
        },
        Anime{.id = 2, .titles = {.romaji = "Private"}},
        Anime{.id = 3, .titles = {.romaji = "Not in list"}},
    });
    anime::db()->updateEntries({
        ListEntry{
            .animeId = 1,
            .watchedEpisodes = 3,
            .score = 85,
            .status = anime::list::Status::Watching,
            .rewatching = true,
        },
        ListEntry{
            .animeId = 2,
            .status = anime::list::Status::Watching,
            .isPrivate = true,
        },
    });
  }

  void shareableAnime() {
    QCOMPARE(share::shareableAnime(1), anime::db()->item(1));
    QCOMPARE(share::shareableAnime(2), nullptr);
    QCOMPARE(share::shareableAnime(3), anime::db()->item(3));
    QCOMPARE(share::shareableAnime(4), nullptr);
  }

  void toJson() {
    const Event event{
        .type = EventType::Playing,
        .animeId = 1,
        .episode = 4,
        .time = QDateTime{QDate{2026, 1, 2}, QTime{3, 4, 5}, QTimeZone{3600}},
    };

    const auto json = share::toJson(event);
    QCOMPARE(json["version"].toInt(), share::kEventVersion);
    QCOMPARE(json["event"].toString(), u"playing"_s);
    QCOMPARE(json["timestamp"].toString(), u"2026-01-02T02:04:05Z"_s);
    QCOMPARE(json["service"].toString(), u"anilist"_s);

    const auto anime = json["anime"].toObject();
    QCOMPARE(anime["id"].toInt(), 1);
    QCOMPARE(anime["title"].toString(), u"Title"_s);
    QCOMPARE(anime["episodes"].toInt(), 12);
    QCOMPARE(anime["image"].toString(), u"https://example.com/1.jpg"_s);
    QCOMPARE(anime["url"].toString(), u"https://anilist.co/anime/1"_s);

    QCOMPARE(json["episode"]["number"].toInt(), 4);

    const auto entry = json["entry"].toObject();
    QCOMPARE(entry["status"].toString(), u"watching"_s);
    QCOMPARE(entry["progress"].toInt(), 3);
    QCOMPARE(entry["score"].toInt(), 85);
    QVERIFY(entry["rewatching"].toBool());
  }

  void toJsonOmitsUnknownFields() {
    const auto json = share::toJson(Event{.type = EventType::Stopped, .animeId = 3});
    QCOMPARE(json["event"].toString(), u"stopped"_s);
    QVERIFY(!json.contains(u"episode"_s));
    QVERIFY(!json.contains(u"entry"_s));

    const auto anime = json["anime"].toObject();
    QVERIFY(!anime.contains(u"episodes"_s));
    QVERIFY(!anime.contains(u"image"_s));
  }

  void toJsonOmitsPrivateAnime() {
    const auto json = share::toJson(Event{.type = EventType::Updated, .animeId = 2, .episode = 1});
    QCOMPARE(json["event"].toString(), u"updated"_s);
    QVERIFY(!json.contains(u"anime"_s));
    QVERIFY(!json.contains(u"entry"_s));
    QCOMPARE(json["episode"]["number"].toInt(), 1);
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(EventTest)
#include "event_test.moc"
