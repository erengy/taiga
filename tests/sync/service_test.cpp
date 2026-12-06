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

#include "sync/service.hpp"

#include <QTest>

#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "sync/queue.hpp"
#include "sync/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using sync::ServiceId;

class ServiceTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
    sync::queue()->init();
  }

  void init() {
    while (!anime::db()->entries().isEmpty()) {
      anime::db()->deleteEntry(anime::db()->entries().firstKey());
    }
    sync::queue()->clear();
  }

  void serviceSlugRoundTrip() {
    for (const auto id : {ServiceId::MyAnimeList, ServiceId::Kitsu, ServiceId::AniList}) {
      QCOMPARE(sync::serviceIdFromSlug(sync::serviceSlug(id)), id);
    }
    QCOMPARE(sync::serviceIdFromSlug(u"taiga"_s), ServiceId::Unknown);
    QCOMPARE(sync::serviceIdFromSlug(u"AniList"_s), ServiceId::Unknown);
  }

  void serviceName() {
    QCOMPARE(sync::serviceName(ServiceId::MyAnimeList), u"MyAnimeList"_s);
    QCOMPARE(sync::serviceName(ServiceId::Unknown), u"Taiga"_s);
    QCOMPARE(sync::tagMessage(ServiceId::Kitsu, u"Message"_s), u"[Kitsu] Message"_s);
  }

  void currentServiceFollowsSettings() {
    sync::settings::setService("kitsu");
    QCOMPARE(sync::currentServiceId(), ServiceId::Kitsu);
    QCOMPARE(sync::animePageUrl(1), u"https://kitsu.app/anime/1"_s);

    sync::settings::setService("anilist");
    QCOMPARE(sync::currentServiceId(), ServiceId::AniList);
    QCOMPARE(sync::animePageUrl(1), u"https://anilist.co/anime/1"_s);

    sync::settings::setService("unknown");
    QCOMPARE(sync::currentServiceId(), ServiceId::Unknown);
    QVERIFY(sync::animePageUrl(1).isEmpty());
    QVERIFY(!sync::isUserAuthenticated());
  }

  void pruneMissingEntries() {
    for (const int id : {1, 2, 3}) {
      anime::db()->updateEntry(anime::list::Entry{.animeId = id});
    }
    sync::queue()->push(2, anime::list::Field::Episode);

    sync::pruneMissingEntries({1});

    QVERIFY(anime::db()->entry(1));
    QVERIFY(anime::db()->entry(2));
    QVERIFY(!anime::db()->entry(3));
  }

  void invalidateAnime() {
    for (const int id : {1, 2}) {
      anime::db()->updateItem(Anime{.id = id});
      anime::db()->updateEntry(anime::list::Entry{.animeId = id});
    }
    sync::queue()->push(2, anime::list::Field::Episode);

    sync::invalidateAnime(1);
    sync::invalidateAnime(2);

    QVERIFY(!anime::db()->item(1));
    QVERIFY(!anime::db()->entry(1));
    QVERIFY(anime::db()->item(2));
    QVERIFY(anime::db()->entry(2));
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(ServiceTest)
#include "service_test.moc"
