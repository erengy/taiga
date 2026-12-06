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

#include "share/discord_rpc.hpp"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QTest>
#include <QUuid>
#include <chrono>

#include "share/discord_ipc.hpp"
#include "share/fake_discord.hpp"

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;
using share::discord::Activity;
using share::discord::ActivityManager;
using share::discord::ActivityType;
using share::discord::StatusDisplayType;
using share::discord::ipc::Client;
using share::discord::ipc::Opcode;
using test::FakeDiscord;

class DiscordRpcTest : public QObject {
  Q_OBJECT

private slots:
  void init() {
    // A unique name, so that the real Discord app is never involved
    prefix_ = u"taiga-test-%1-"_s.arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
  }

  void emptyActivity() {
    const auto json = share::discord::toJson(Activity{});
    QCOMPARE(json, (QJsonObject{{"type", 0}}));
  }

  void fullActivity() {
    const Activity activity{
        .type = ActivityType::Watching,
        .statusDisplayType = StatusDisplayType::Details,
        .details = u"Title"_s,
        .detailsUrl = u"https://example.com/details"_s,
        .state = u"Episode 1"_s,
        .stateUrl = u"https://example.com/state"_s,
        .startTime = 1700000000,
        .largeImage = u"large"_s,
        .largeText = u"Large"_s,
        .largeUrl = u"https://example.com/large"_s,
        .smallImage = u"small"_s,
        .smallText = u"Small"_s,
        .smallUrl = u"https://example.com/small"_s,
        .buttons = {{.label = u"Button"_s, .url = u"https://example.com/button"_s}},
    };

    const auto json = share::discord::toJson(activity);
    QCOMPARE(json["type"].toInt(), 3);
    QCOMPARE(json["status_display_type"].toInt(), 2);
    QCOMPARE(json["details"].toString(), u"Title"_s);
    QCOMPARE(json["details_url"].toString(), u"https://example.com/details"_s);
    QCOMPARE(json["state"].toString(), u"Episode 1"_s);
    QCOMPARE(json["state_url"].toString(), u"https://example.com/state"_s);
    QCOMPARE(json["timestamps"]["start"].toInteger(), 1700000000);

    const QJsonObject assets{
        {"large_image", "large"},
        {"large_text", "Large"},
        {"large_url", "https://example.com/large"},
        {"small_image", "small"},
        {"small_text", "Small"},
        {"small_url", "https://example.com/small"},
    };
    QCOMPARE(json["assets"].toObject(), assets);

    const QJsonArray buttons{
        QJsonObject{{"label", "Button"}, {"url", "https://example.com/button"}},
    };
    QCOMPARE(json["buttons"].toArray(), buttons);
  }

  void textsAreTrimmed() {
    const Activity activity{
        .details = u"  Title  "_s,
        .state = u" A "_s,
        .largeText = QString(200, u'a'),
    };

    const auto json = share::discord::toJson(activity);
    QCOMPARE(json["details"].toString(), u"Title"_s);
    QVERIFY(!json.contains(u"state"_s));  // too short

    const auto largeText = json["assets"]["large_text"].toString();
    QCOMPARE(largeText.size(), 128);
    QVERIFY(largeText.endsWith(u"…"_s));
  }

  void statusDisplayTypeNeedsField() {
    const auto json = share::discord::toJson(Activity{
        .statusDisplayType = StatusDisplayType::State,
        .details = u"Title"_s,
    });
    QVERIFY(!json.contains(u"status_display_type"_s));

    const auto name = share::discord::toJson(Activity{
        .statusDisplayType = StatusDisplayType::Name,
        .details = u"Title"_s,
    });
    QVERIFY(!name.contains(u"status_display_type"_s));
  }

  void invalidButtonsAreSkipped() {
    const Activity activity{
        .buttons =
            {
                {.label = u" "_s, .url = u"https://example.com/1"_s},
                {.label = u"No URL"_s},
                {.label = u"Long URL"_s, .url = u"https://example.com/"_s + QString(600, u'a')},
                {.label = QString(40, u'b'), .url = u"https://example.com/2"_s},
                {.label = u"Second"_s, .url = u"https://example.com/3"_s},
                {.label = u"Third"_s, .url = u"https://example.com/4"_s},
            },
    };

    const auto buttons = share::discord::toJson(activity).value("buttons").toArray();
    QCOMPARE(buttons.size(), 2);
    QCOMPARE(buttons[0]["label"].toString().size(), 32);
    QCOMPARE(buttons[0]["url"].toString(), u"https://example.com/2"_s);
    QCOMPARE(buttons[1]["label"].toString(), u"Second"_s);
  }

  void activityIsSentWhenReady() {
    FakeDiscord discord{socketName()};
    ActivityManager manager{createClient()};
    const Activity activity{.details = u"Title"_s};
    manager.setActivity(activity);
    manager.open();

    QTRY_COMPARE(discord.frames().size(), 1);
    QVERIFY(discord.commands().isEmpty());
    discord.sendReady();

    QTRY_COMPARE(discord.commands().size(), 1);
    const auto command = discord.commands()[0];
    QCOMPARE(command["cmd"].toString(), u"SET_ACTIVITY"_s);
    QCOMPARE(command["args"]["pid"].toInteger(), QCoreApplication::applicationPid());
    QCOMPARE(command["args"]["activity"].toObject(), share::discord::toJson(activity));
  }

  void sameActivityIsSentOnce() {
    FakeDiscord discord{socketName()};
    auto* client = createClient();
    ActivityManager manager{client};
    openReady(manager, *client, discord);

    manager.setActivity({.details = u"Title"_s});
    QTRY_COMPARE(discord.commands().size(), 1);

    manager.setActivity({.details = u"Title"_s});
    QTest::qWait(100);
    QCOMPARE(discord.commands().size(), 1);

    manager.setActivity({.details = u"Other"_s});
    QTRY_COMPARE(discord.commands().size(), 2);
    QCOMPARE(discord.commands()[1]["args"]["activity"]["details"].toString(), u"Other"_s);
  }

  void clearActivity() {
    FakeDiscord discord{socketName()};
    auto* client = createClient();
    ActivityManager manager{client};
    openReady(manager, *client, discord);

    // Nothing to clear
    manager.clearActivity();
    QTest::qWait(100);
    QVERIFY(discord.commands().isEmpty());

    manager.setActivity({.details = u"Title"_s});
    manager.clearActivity();
    QTRY_COMPARE(discord.commands().size(), 2);
    const auto args = discord.commands()[1]["args"].toObject();
    QCOMPARE(args["pid"].toInteger(), QCoreApplication::applicationPid());
    QVERIFY(!args.contains(u"activity"_s));

    manager.clearActivity();
    QTest::qWait(100);
    QCOMPARE(discord.commands().size(), 2);
  }

  void activityIsSentAgainAfterReconnecting() {
    FakeDiscord discord{socketName()};
    auto* client = createClient();
    ActivityManager manager{client};
    openReady(manager, *client, discord);
    manager.setActivity({.details = u"Title"_s});
    QTRY_COMPARE(discord.commands().size(), 1);

    discord.disconnectClient();
    QTRY_COMPARE(discord.connections(), 2);
    QTRY_COMPARE(discord.frames().size(), 3);
    QCOMPARE(discord.frames()[2].opcode, Opcode::Handshake);

    discord.sendReady();
    QTRY_COMPARE(discord.commands().size(), 2);
    QCOMPARE(discord.commands()[1]["args"]["activity"]["details"].toString(), u"Title"_s);
  }

  void closeDisconnects() {
    FakeDiscord discord{socketName()};
    auto* client = createClient();
    ActivityManager manager{client};
    openReady(manager, *client, discord);

    manager.close();
    QTRY_VERIFY(!discord.isConnected());
  }

private:
  QString socketName() const {
    return test::discordSocketName(prefix_, 0);
  }

  Client* createClient() const {
    return new Client{u"123"_s, nullptr, prefix_, 50ms};
  }

  static void openReady(ActivityManager& manager, const Client& client, FakeDiscord& discord) {
    manager.open();
    QTRY_COMPARE(discord.frames().size(), 1);
    discord.sendReady();
    QTRY_VERIFY(client.isReady());
  }

  QString prefix_;
};

QTEST_GUILESS_MAIN(DiscordRpcTest)
#include "discord_rpc_test.moc"
