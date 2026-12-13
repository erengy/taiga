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

#include "sync/myanimelist/myanimelist.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>
#include <QUrlQuery>
#include <optional>

#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "sync/queue.hpp"
#include "sync/settings.hpp"
#include "taiga/accounts.hpp"
#include "taiga/network.hpp"
#include "utils/data_folder.hpp"
#include "utils/fake_network.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::list::Field;
using sync::myanimelist::Service;

namespace {

QByteArray searchPage(const QList<int>& ids, const std::optional<int> nextOffset = {}) {
  QJsonArray data;
  for (const int id : ids) data.append(QJsonObject{{"node", QJsonObject{{"id", id}}}});
  QJsonObject paging;
  if (nextOffset) {
    paging["next"] = u"https://api.myanimelist.net/v2/anime?offset=%1"_s.arg(*nextOffset);
  }
  return QJsonDocument{QJsonObject{{"data", data}, {"paging", paging}}}.toJson();
}

const test::FakeResponse kExpiredToken{
    .status = 401,
    .headers = {{"WWW-Authenticate", R"(Bearer error="invalid_token")"}},
};

}  // namespace

class MyAnimeListTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    taiga::setNetwork(&network_);
    anime::db()->init();
    sync::queue()->init();
    sync::settings::setService("myanimelist");
    taiga::accounts()->setMyanimelistUsername("user");
    taiga::accounts()->setMyanimelistAccessToken("token");
  }

  void init() {
    network_.reset();
    while (!anime::db()->entries().isEmpty()) {
      anime::db()->deleteEntry(anime::db()->entries().firstKey());
    }
    sync::queue()->clear();
    taiga::accounts()->setMyanimelistAuthenticated(true);
    taiga::accounts()->setMyanimelistRefreshToken("refresh");
  }

  void cleanup() {
    QVERIFY(waitForReplies());
  }

  void authenticateUser() {
    taiga::accounts()->setMyanimelistAuthenticated(false);
    network_.respond(200, R"({"id": 1, "name": "user2"})");
    network_.respond(200, R"({"data": [], "paging": {}})");

    Service::instance()->authenticateUser();
    QVERIFY(waitForReplies());

    QVERIFY(taiga::accounts()->myanimelistAuthenticated());
    QCOMPARE(taiga::accounts()->myanimelistUsername(), "user2");

    // Then synchronizes
    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 2);
    QCOMPARE(requests[0].url.path(), u"/v2/users/@me"_s);
    QCOMPARE(requests[1].url.path(), u"/v2/users/user2/animelist"_s);

    taiga::accounts()->setMyanimelistUsername("user");
  }

  void fetchAnime() {
    network_.respond(200, R"({"id": 1, "title": "Title", "num_episodes": 12})");

    Service::instance()->fetchAnime(1);
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].method, "GET");
    QCOMPARE(requests[0].url.path(), u"/v2/anime/1"_s);
    QCOMPARE(requests[0].request.rawHeader("Authorization"), "Bearer token");

    const auto* item = anime::db()->item(1);
    QVERIFY(item);
    QCOMPARE(item->episodeCount, 12);
  }

  void fetchAnimeNotFound() {
    anime::db()->updateItem(Anime{.id = 1});
    network_.respond(404, {});

    Service::instance()->fetchAnime(1);
    QVERIFY(waitForReplies());

    QVERIFY(!anime::db()->item(1));
  }

  void fetchListEntriesFollowsPages() {
    anime::db()->updateEntry(ListEntry{.animeId = 3});
    // Not a raw string, since moc misreads `//` in those as a comment
    network_.respond(
        200, R"({"data": [{"node": {"id": 1}, "list_status": {"num_episodes_watched": 5}}], )"
             "\"paging\": {\"next\": "
             "\"https://api.myanimelist.net/v2/users/user/animelist?offset=1\"}}");
    network_.respond(200, R"({"data": [{"node": {"id": 2}, "list_status": {}}], "paging": {}})");
    const QSignalSpy spy{Service::instance(), &Service::listEntriesFetched};

    Service::instance()->fetchListEntries();
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 2);
    QCOMPARE(requests[0].url.path(), u"/v2/users/user/animelist"_s);
    QCOMPARE(QUrlQuery{requests[1].url}.queryItemValue(u"offset"_s), u"1"_s);

    QCOMPARE(spy.count(), 1);
    const auto* entry = anime::db()->entry(1);
    QVERIFY(entry);
    QCOMPARE(entry->watchedEpisodes, 5);
    QVERIFY(anime::db()->entry(2));
    QVERIFY(!anime::db()->entry(3));
  }

  void searchByText() {
    const sync::SearchParams params{.text = u"fma"_s};
    network_.respond(200, searchPage({1, 2}, 100));
    const QSignalSpy spy{Service::instance(), &Service::searchCompleted};

    Service::instance()->search(params);
    QVERIFY(waitForReplies());

    // Only season results are paged through
    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].url.path(), u"/v2/anime"_s);
    const QUrlQuery query{requests[0].url};
    QCOMPARE(query.queryItemValue(u"q"_s), u"fma"_s);
    QCOMPARE(query.queryItemValue(u"offset"_s), u"0"_s);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<QList<int>>(), (QList<int>{1, 2}));
    QVERIFY(anime::db()->item(2));
  }

  void searchSeasonFollowsPages() {
    const sync::SearchParams params{.year = 2024, .season = anime::SeasonName::Spring};
    network_.respond(200, searchPage({1}, 500));
    network_.respond(200, searchPage({2}));
    const QSignalSpy spy{Service::instance(), &Service::searchCompleted};

    Service::instance()->search(params);
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 2);
    QCOMPARE(requests[0].url.path(), u"/v2/anime/season/2024/spring"_s);
    QCOMPARE(QUrlQuery{requests[1].url}.queryItemValue(u"offset"_s), u"500"_s);

    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(0).at(1).value<QList<int>>(), QList<int>{1});
    QCOMPARE(spy.at(1).at(1).value<QList<int>>(), QList<int>{2});
  }

  void searchFails() {
    network_.respond(500, {});
    const QSignalSpy spy{Service::instance(), &Service::searchCompleted};

    Service::instance()->search({.text = u"fma"_s});
    QVERIFY(waitForReplies());

    QCOMPARE(spy.count(), 1);
    QVERIFY(spy.at(0).at(1).value<QList<int>>().isEmpty());
  }

  void errorMessage_data() {
    QTest::addColumn<test::FakeResponse>("response");
    QTest::addColumn<QString>("message");

    QTest::newRow("header") << test::FakeResponse{
        .status = 401,
        .headers = {{"WWW-Authenticate",
                     R"(Bearer error="invalid_request", error_description="Bad request")"}},
    } << u"Bad request"_s;
    QTest::newRow("message and hint")
        << test::FakeResponse{.status = 400, .body = R"({"message": "Invalid", "hint": "Why"})"}
        << u"Invalid (Why)"_s;
    QTest::newRow("hint") << test::FakeResponse{.status = 400, .body = R"({"hint": "Why"})"}
                          << u"Why"_s;
    QTest::newRow("forbidden") << test::FakeResponse{.status = 403,
                                                     .body = R"({"error": "forbidden"})"}
                               << u"Please set up your account via Settings."_s;
    QTest::newRow("ddos protection")
        << test::FakeResponse{.status = 503, .headers = {{"Server", "cloudflare"}}}
        << u"Cannot connect to server because of DDoS protection (Server: cloudflare)"_s;
  }

  void errorMessage() {
    QFETCH(const test::FakeResponse, response);
    QFETCH(const QString, message);

    network_.respond(response);
    const QSignalSpy spy{Service::instance(), &Service::errorOccurred};

    Service::instance()->fetchAnime(1);
    QVERIFY(waitForReplies());

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), message);
  }

  void updateListEntry() {
    anime::db()->updateEntry(ListEntry{.animeId = 1, .watchedEpisodes = 6, .notes = "Notes"});
    sync::queue()->push(1, Field::Episode);
    network_.respond(200, R"({"status": "watching", "num_episodes_watched": 6})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].method, "PATCH");
    QCOMPARE(requests[0].url.path(), u"/v2/anime/1/my_list_status"_s);
    QCOMPARE(requests[0].body, "num_watched_episodes=6");
    QCOMPARE(sync::queue()->count(), 0);
  }

  void deleteMissingListEntry() {
    anime::db()->updateEntry(ListEntry{.animeId = 1, .pendingDelete = true});
    sync::queue()->pushDelete(1);
    network_.respond(404, {});

    sync::queue()->process();
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].method, "DELETE");
    QCOMPARE(sync::queue()->count(), 0);
    QVERIFY(!anime::db()->entry(1));
  }

  void expiredTokenIsRefreshed() {
    anime::db()->updateEntry(ListEntry{.animeId = 1, .watchedEpisodes = 6});
    sync::queue()->push(1, Field::Episode);
    network_.respond(kExpiredToken);
    network_.respond(200, R"({"access_token": "token2", "refresh_token": "refresh2"})");
    network_.respond(200, R"({"num_episodes_watched": 6})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 3);
    QCOMPARE(requests[1].url, QUrl{sync::myanimelist::kTokenUrl});
    QVERIFY(requests[1].body.contains("refresh_token=refresh"));
    QCOMPARE(requests[2].request.rawHeader("Authorization"), "Bearer token2");
    QCOMPARE(taiga::accounts()->myanimelistAccessToken(), "token2");
    QCOMPARE(taiga::accounts()->myanimelistRefreshToken(), "refresh2");
    QCOMPARE(sync::queue()->count(), 0);
  }

  void failedRefreshCompletesQueueItem() {
    anime::db()->updateEntry(ListEntry{.animeId = 1, .watchedEpisodes = 6});
    sync::queue()->push(1, Field::Episode);
    network_.respond(kExpiredToken);
    network_.respond(400, R"({"error": "invalid_grant"})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    QCOMPARE(network_.requests().size(), 2);
    QVERIFY(!taiga::accounts()->myanimelistAuthenticated());
    QCOMPARE(sync::queue()->count(), 1);
    QCOMPARE(sync::queue()->currentItem()->retryCount, 1);

    // The queue isn't stuck waiting for the item
    taiga::accounts()->setMyanimelistAuthenticated(true);
    network_.respond(200, R"({"num_episodes_watched": 6})");
    sync::queue()->process();
    QVERIFY(waitForReplies());
    QCOMPARE(network_.requests().size(), 3);
    QCOMPARE(sync::queue()->count(), 0);
  }

private:
  bool waitForReplies() const {
    return QTest::qWaitFor([this] { return !network_.hasPendingReplies(); });
  }

  test::DataFolder dataFolder_;
  test::FakeNetwork network_;
};

QTEST_GUILESS_MAIN(MyAnimeListTest)
#include "myanimelist_test.moc"
