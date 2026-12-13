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

#include "taiga/network.hpp"

#include <QNetworkProxy>
#include <QTest>

#include "taiga/config.h"
#include "taiga/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;

class NetworkTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
  }

  void formUrlEncode_data() {
    QTest::addColumn<QString>("value");
    QTest::addColumn<QByteArray>("encoded");

    QTest::newRow("plain") << "abc" << QByteArray{"key=abc"};
    QTest::newRow("space") << "a b" << QByteArray{"key=a%20b"};
    QTest::newRow("plus") << "C++" << QByteArray{"key=C%2B%2B"};
    QTest::newRow("percent") << "100%41" << QByteArray{"key=100%2541"};
    QTest::newRow("separators") << "a&b=c" << QByteArray{"key=a%26b%3Dc"};
    QTest::newRow("unicode") << "日常" << QByteArray{"key=%E6%97%A5%E5%B8%B8"};
  }

  void formUrlEncode() {
    QFETCH(const QString, value);
    QFETCH(const QByteArray, encoded);

    QCOMPARE(taiga::formUrlEncode({{u"key"_s, value}}), encoded);
  }

  void formUrlEncodeJoinsPairs() {
    QCOMPARE(taiga::formUrlEncode({{u"a"_s, u"1"_s}, {u"b"_s, u"2"_s}}), "a=1&b=2");
    QCOMPARE(taiga::formUrlEncode({}), "");
  }

  void userAgentHasAppNameAndVersion() {
    const auto headers = taiga::NetworkAccessManager::commonHeaders();
    const auto userAgent = headers.value(QHttpHeaders::WellKnownHeader::UserAgent);
    QCOMPARE(userAgent,
             u"%1/%2.%3"_s.arg(TAIGA_APP_NAME).arg(TAIGA_VERSION_MAJOR).arg(TAIGA_VERSION_MINOR));
  }

  void proxyFollowsSettings() {
    QCOMPARE(taiga::network()->proxy().type(), QNetworkProxy::DefaultProxy);

    taiga::settings::setProxyType(QNetworkProxy::Socks5Proxy);
    taiga::settings::setProxyHost("127.0.0.1");
    taiga::settings::setProxyPort(1080);
    taiga::settings::setProxyUsername("user");
    QTRY_COMPARE(taiga::network()->proxy().hostName(), u"127.0.0.1"_s);

    const auto proxy = taiga::network()->proxy();
    QCOMPARE(proxy.type(), QNetworkProxy::Socks5Proxy);
    QCOMPARE(proxy.port(), 1080);
    QCOMPARE(proxy.user(), u"user"_s);

    taiga::settings::setProxyHost({});
    QTRY_COMPARE(taiga::network()->proxy().type(), QNetworkProxy::DefaultProxy);
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(NetworkTest)
#include "network_test.moc"
