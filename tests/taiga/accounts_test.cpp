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

#include "taiga/accounts.hpp"

#include <QSignalSpy>
#include <QTest>

#include "utils/data_folder.hpp"

class AccountsTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
  }

  void newKitsuCredentialsClearSession() {
    auto* accounts = taiga::accounts();
    accounts->setKitsuCredentials("old@example.com", "old", "password");
    accounts->setKitsuAccessToken("access");
    accounts->setKitsuRefreshToken("refresh");
    accounts->setKitsuUserId("1");
    accounts->setKitsuAuthenticated(true);

    accounts->setKitsuCredentials("new@example.com", "new", "password");

    QCOMPARE(accounts->kitsuEmail(), "new@example.com");
    QCOMPARE(accounts->kitsuUsername(), "new");
    QVERIFY(accounts->kitsuAccessToken().empty());
    QVERIFY(accounts->kitsuRefreshToken().empty());
    QVERIFY(accounts->kitsuUserId().empty());
    QVERIFY(!accounts->kitsuAuthenticated());
  }

  void sameKitsuCredentialsKeepSession() {
    auto* accounts = taiga::accounts();
    accounts->setKitsuCredentials("user@example.com", "user", "password");
    accounts->setKitsuAccessToken("access");
    accounts->setKitsuAuthenticated(true);

    accounts->setKitsuCredentials("user@example.com", "user", "password");

    QCOMPARE(accounts->kitsuAccessToken(), "access");
    QVERIFY(accounts->kitsuAuthenticated());
  }

  void authenticationChangeIsEmitted() {
    const QSignalSpy spy{taiga::accounts(), &taiga::Accounts::authenticationChanged};
    taiga::accounts()->setAnilistAuthenticated(true);
    taiga::accounts()->setMyanimelistAuthenticated(false);
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(0).first(), true);
    QCOMPARE(spy.at(1).first(), false);
  }

  void serviceUsernameIsPerService() {
    auto* accounts = taiga::accounts();
    accounts->setAnilistUsername("anilist-user");
    accounts->setKitsuUsername("kitsu-user");
    accounts->setMyanimelistUsername("mal-user");

    QCOMPARE(accounts->serviceUsername("anilist"), "anilist-user");
    QCOMPARE(accounts->serviceUsername("kitsu"), "kitsu-user");
    QCOMPARE(accounts->serviceUsername("myanimelist"), "mal-user");
    QVERIFY(accounts->serviceUsername("other").empty());
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(AccountsTest)
#include "accounts_test.moc"
