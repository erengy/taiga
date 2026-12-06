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

#include "compat/settings.hpp"

#include <QTest>
#include <chrono>

using namespace std::chrono_literals;

class SettingsTest : public QObject {
  Q_OBJECT

private slots:
  void readsSettings() {
    const auto settings = compat::v1::readSettings(path());

    QCOMPARE(settings.syncService, "myanimelist");
    QCOMPARE(settings.updateDelay, 90s);
    QCOMPARE(settings.updatePauseWhenUnfocused, true);
    QCOMPARE(settings.updateLibraryOnly, true);
    QCOMPARE(settings.updateOnPlayerClose, false);
    QCOMPARE(settings.libraryFolders, (std::vector<std::string>{"D:\\Anime", "E:\\Anime"}));
    QCOMPARE(settings.detectionInterval, 5s);
    QCOMPARE(settings.disabledPlayers, std::vector<std::string>{"Winamp"});
    QCOMPARE(settings.streamingDetectionEnabled, true);
    QCOMPARE(settings.sharingEnabled, false);
    QCOMPARE(settings.appTitleLanguage, anime::TitleLanguage::English);
    QCOMPARE(settings.discordEnabled, true);
  }

  void readsProxy() {
    const auto settings = compat::v1::readSettings(path());

    QCOMPARE(settings.proxyType, QNetworkProxy::Socks5Proxy);
    QCOMPARE(settings.proxyHost, "127.0.0.1");
    QCOMPARE(settings.proxyPort, 1080);
    QCOMPARE(settings.proxyUsername, "proxy-user");
    QCOMPARE(settings.proxyPassword, "proxy-password");
  }

  void readsAccounts() {
    const auto settings = compat::v1::readSettings(path());

    QCOMPARE(settings.anilistUsername, "anilist-user");
    QCOMPARE(settings.anilistToken, "anilist-token");
    QCOMPARE(settings.kitsuEmail, "user@example.com");
    QCOMPARE(settings.kitsuUsername, "kitsu-user");
    QCOMPARE(settings.kitsuPassword, "password");
    QCOMPARE(settings.myanimelistUsername, "mal-user");
    QCOMPARE(settings.myanimelistAccessToken, "access");
    QCOMPARE(settings.myanimelistRefreshToken, "refresh");
  }

  void readsAnimeSettingsWithValues() {
    const auto items = compat::v1::readAnimeSettings(path());
    QCOMPARE(items.size(), 1);
    QCOMPARE(items[0].id, 5114);
    QCOMPARE(items[0].folder, "D:\\Anime\\FMA");
    QCOMPARE(items[0].synonyms, (std::vector<std::string>{"Hagane", "FMA"}));
  }

  void missingFileHasNoSettings() {
    const auto settings = compat::v1::readSettings(TAIGA_TEST_DATA_DIR "/missing.xml");
    QVERIFY(!settings.syncService);
    QVERIFY(!settings.libraryFolders);
  }

private:
  static std::string path() {
    return TAIGA_TEST_DATA_DIR "/v1/settings.xml";
  }
};

QTEST_APPLESS_MAIN(SettingsTest)
#include "settings_test.moc"
