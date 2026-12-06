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

#include "app/migration.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QNetworkProxy>
#include <QTest>
#include <chrono>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list.hpp"
#include "media/anime_settings.hpp"
#include "media/settings.hpp"
#include "share/settings.hpp"
#include "sync/queue.hpp"
#include "sync/settings.hpp"
#include "taiga/accounts.hpp"
#include "taiga/settings.hpp"
#include "taiga/settings_store.hpp"
#include "track/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;
using anime::list::Field;
using anime::list::Status;

// Steps run in order, as on startup: settings, then database, history and queue.
class MigrationTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
  }

  void missingV1DataChangesNothing() {
    app::migrateSettingsFromV1();
    QVERIFY(!taiga::settingsStore()->exists());
  }

  void settings() {
    QVERIFY(copyV1Data());
    app::migrateSettingsFromV1();

    QCOMPARE(anime::settings::titleLanguage(), anime::TitleLanguage::English);
    QCOMPARE(track::settings::detectionInterval(), 5s);
    QCOMPARE(track::settings::disabledPlayers(), std::vector<std::string>{"Winamp"});
    QCOMPARE(track::settings::libraryFolders(),
             (std::vector<std::string>{"D:\\Anime", "E:\\Anime"}));
    QVERIFY(track::settings::streamingDetectionEnabled());
    QCOMPARE(track::settings::updateDelay(), 90s);
    QVERIFY(track::settings::updateLibraryOnly());
    QVERIFY(track::settings::updatePauseWhenUnfocused());
    QCOMPARE(track::settings::updateTrigger(), track::UpdateTrigger::AfterDelay);
    QVERIFY(!share::settings::enabled());
    QVERIFY(share::settings::discordEnabled());
    QCOMPARE(sync::settings::service(), "myanimelist");

    QCOMPARE(taiga::settings::proxyType(), QNetworkProxy::Socks5Proxy);
    QCOMPARE(taiga::settings::proxyHost(), "127.0.0.1");
    QCOMPARE(taiga::settings::proxyPort(), 1080);
    QCOMPARE(taiga::settings::proxyUsername(), "proxy-user");
    QCOMPARE(taiga::settings::proxyPassword(), "proxy-password");

    const auto& accounts = *taiga::accounts();
    QCOMPARE(accounts.anilistUsername(), "anilist-user");
    QCOMPARE(accounts.anilistToken(), "anilist-token");
    QCOMPARE(accounts.kitsuEmail(), "user@example.com");
    QCOMPARE(accounts.kitsuUsername(), "kitsu-user");
    QCOMPARE(accounts.kitsuPassword(), "password");
    QCOMPARE(accounts.myanimelistUsername(), "mal-user");
    QCOMPARE(accounts.myanimelistAccessToken(), "access");
    QCOMPARE(accounts.myanimelistRefreshToken(), "refresh");
  }

  void database() {
    anime::db()->init();
    app::migrateDatabaseFromV1();

    // Only anime with an ID of the selected service
    QCOMPARE(anime::db()->items().keys(), (QList<int>{1, 5114}));

    QCOMPARE(anime::db()->entries().keys(), (QList<int>{1, 5114}));
    QCOMPARE(anime::db()->entry(5114)->watchedEpisodes, 64);
    QCOMPARE(anime::db()->entry(5114)->id, 123456789);

    const auto* settings = anime::db()->settings(5114);
    QVERIFY(settings);
    QCOMPARE(settings->folder, "D:\\Anime\\FMA");
    QCOMPARE(settings->synonyms, (std::vector<std::string>{"Hagane", "FMA"}));
  }

  void history() {
    anime::history()->init();
    app::migrateHistoryFromV1();

    const auto& items = anime::history()->items();
    QCOMPARE(items.size(), 3);
    QCOMPARE(items[0].animeId, 5114);
    QCOMPARE(items[0].episode, 63);
  }

  void queue() {
    sync::queue()->init();
    app::migrateQueueFromV1();

    QCOMPARE(sync::queue()->count(), 2);
    QVERIFY(sync::queue()->hasItem(1));
    QVERIFY(sync::queue()->hasItem(5114));
    QVERIFY(!sync::queue()->hasItem(30));
    QCOMPARE(sync::queue()->currentItem()->animeId, 1);
    QCOMPARE(sync::queue()->currentItem()->dirty, Field::Episode);

    // v1 stored local time
    const auto time = QDateTime(QDate{2024, 5, 10}, QTime{20, 0}).toSecsSinceEpoch();
    const auto* update = anime::db()->entry(1);
    QCOMPARE(update->watchedEpisodes, 6);
    QCOMPARE(update->status, Status::Watching);
    QCOMPARE(update->lastUpdated, time);

    const auto* full = anime::db()->entry(5114);
    QCOMPARE(full->watchedEpisodes, 64);
    QCOMPARE(full->score, 90);
    QVERIFY(full->rewatching);
    QCOMPARE(full->rewatchedTimes, 3);
    QCOMPARE(full->notes, "Again");
    QCOMPARE(full->dateStarted, FuzzyDate{"2024-05-11"});
    QCOMPARE(full->dateCompleted, FuzzyDate{"2024-05-12"});

    // Watching an episode adds it to history, at the time it was watched
    const auto& history = anime::history()->items();
    QCOMPARE(history.size(), 4);
    QCOMPARE(history.last().animeId, 1);
    QCOMPARE(history.last().episode, 6);
    QCOMPARE(history.last().time, time);
  }

private:
  // Lays out the v1 test data as v1 did, with user files under `<username>@<service>`
  bool copyV1Data() const {
    const QDir source{TAIGA_TEST_DATA_DIR "/v1"_L1};
    const QDir target{dataFolder_.path() + u"/v1"_s};
    const auto userFolder = u"user/mal-user@myanimelist"_s;

    if (!target.mkpath(u"db"_s) || !target.mkpath(userFolder)) return false;

    return QFile::copy(source.filePath(u"settings.xml"_s), target.filePath(u"settings.xml"_s)) &&
           QFile::copy(source.filePath(u"db/anime.xml"_s), target.filePath(u"db/anime.xml"_s)) &&
           QFile::copy(source.filePath(u"user/anime.xml"_s),
                       target.filePath(userFolder + u"/anime.xml"_s)) &&
           QFile::copy(source.filePath(u"user/history.xml"_s),
                       target.filePath(userFolder + u"/history.xml"_s));
  }

  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(MigrationTest)
#include "migration_test.moc"
