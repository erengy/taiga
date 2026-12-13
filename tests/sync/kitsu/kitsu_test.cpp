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

#include "sync/kitsu/kitsu.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>
#include <QUrlQuery>
#include <optional>

#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "sync/list_updates.hpp"
#include "sync/queue.hpp"
#include "sync/settings.hpp"
#include "taiga/accounts.hpp"
#include "taiga/network.hpp"
#include "utils/data_folder.hpp"
#include "utils/fake_network.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::list::Field;
using sync::kitsu::Service;

namespace {

QByteArray searchPage(const QList<int>& ids, const std::optional<int> nextOffset = {}) {
  QJsonArray data;
  for (const int id : ids) data.append(QJsonObject{{"id", QString::number(id)}});
  QJsonObject links;
  if (nextOffset) {
    links["next"] =
        u"https://kitsu.app/api/edge/anime?page%5Blimit%5D=20&page%5Boffset%5D=%1"_s.arg(
            *nextOffset);
  }
  return QJsonDocument{QJsonObject{{"data", data}, {"links", links}}}.toJson();
}

}  // namespace

class KitsuTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    taiga::setNetwork(&network_);
    anime::db()->init();
    sync::queue()->init();
    sync::settings::setService("kitsu");
  }

  void init() {
    network_.reset();
    while (!anime::db()->entries().isEmpty()) {
      anime::db()->deleteEntry(anime::db()->entries().firstKey());
    }
    sync::queue()->clear();
    taiga::accounts()->setKitsuCredentials("user@example.com", "user", "password");
    taiga::accounts()->setKitsuAuthenticated(true);
    taiga::accounts()->setKitsuAccessToken("token");
    taiga::accounts()->setKitsuRefreshToken("refresh");
    taiga::accounts()->setKitsuUserId("10");
  }

  void cleanup() {
    QVERIFY(waitForReplies());
  }

  void authenticateUser() {
    taiga::accounts()->setKitsuAuthenticated(false);
    taiga::accounts()->setKitsuAccessToken({});
    taiga::accounts()->setKitsuUserId({});
    network_.respond(200, R"({"access_token": "token2", "refresh_token": "refresh2"})");
    network_.respond(200, R"({"data": [{"id": "20", "attributes": {"slug": "user", )"
                          R"("email": "user@example.com", "ratingSystem": "advanced"}}]})");
    network_.respond(200, R"({"data": [], "included": []})");

    Service::instance()->authenticateUser();
    QVERIFY(waitForReplies());

    QVERIFY(taiga::accounts()->kitsuAuthenticated());
    QCOMPARE(taiga::accounts()->kitsuAccessToken(), "token2");
    QCOMPARE(taiga::accounts()->kitsuUserId(), "20");
    QCOMPARE(taiga::accounts()->kitsuRatingSystem(), "advanced");

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 3);
    QCOMPARE(requests[0].url, QUrl{sync::kitsu::kTokenUrl});
    QVERIFY(requests[0].body.contains("grant_type=password"));
    QVERIFY(requests[0].body.contains("username=user%40example.com"));
    QCOMPARE(requests[1].url.path(), u"/api/edge/users"_s);
    QCOMPARE(query(requests[1]).queryItemValue(u"filter[self]"_s), u"true"_s);
    QCOMPARE(requests[1].request.rawHeader("Authorization"), "Bearer token2");

    // Then synchronizes
    QCOMPARE(requests[2].url.path(), u"/api/edge/library-entries"_s);
    QCOMPARE(query(requests[2]).queryItemValue(u"filter[user_id]"_s), u"20"_s);
  }

  void fetchListEntriesResolvesUser() {
    taiga::accounts()->setKitsuAccessToken({});
    taiga::accounts()->setKitsuUserId({});
    anime::db()->updateEntry(ListEntry{.animeId = 3});
    network_.respond(200, R"({"data": [{"id": "20", "attributes": {"slug": "user"}}]})");
    // Not a raw string, since moc misreads `//` in those as a comment
    network_.respond(
        200, R"({"data": [{"id": "100", "attributes": {"status": "current", "progress": 5}, )"
             R"("relationships": {"anime": {"data": {"id": "1"}}}}], )"
             R"("included": [{"id": "1", "type": "anime", "attributes": {}}], )"
             "\"links\": {\"next\": "
             "\"https://kitsu.app/api/edge/library-entries?page%5Boffset%5D=1\"}}");
    network_.respond(200, R"({"data": [{"id": "200", "attributes": {"status": "completed"}, )"
                          R"("relationships": {"anime": {"data": {"id": "2"}}}}], "links": {}})");
    const QSignalSpy spy{Service::instance(), &Service::listEntriesFetched};

    Service::instance()->fetchListEntries();
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 3);
    QCOMPARE(query(requests[0]).queryItemValue(u"filter[slug]"_s), u"user"_s);
    QVERIFY(!requests[0].request.hasRawHeader("Authorization"));
    QCOMPARE(query(requests[1]).queryItemValue(u"filter[user_id]"_s), u"20"_s);
    QCOMPARE(query(requests[2]).queryItemValue(u"page[offset]"_s), u"1"_s);

    QCOMPARE(spy.count(), 1);
    const auto* entry = anime::db()->entry(1);
    QVERIFY(entry);
    QCOMPARE(entry->id, 100);
    QCOMPARE(entry->watchedEpisodes, 5);
    QVERIFY(anime::db()->item(1));
    QVERIFY(anime::db()->entry(2));
    QVERIFY(!anime::db()->entry(3));
  }

  void searchByText() {
    const sync::SearchParams params{.text = u"fma"_s, .type = anime::Type::Tv};
    network_.respond(200, searchPage({1, 2}, 20));
    const QSignalSpy spy{Service::instance(), &Service::searchCompleted};

    Service::instance()->search(params);
    QVERIFY(waitForReplies());

    // Only season results are paged through
    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].url.path(), u"/api/edge/anime"_s);
    const auto items = query(requests[0]);
    QCOMPARE(items.queryItemValue(u"filter[text]"_s), u"fma"_s);
    QCOMPARE(items.queryItemValue(u"filter[subtype]"_s), u"TV"_s);
    QVERIFY(!items.hasQueryItem(u"sort"_s));

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<QList<int>>(), (QList<int>{1, 2}));
    QVERIFY(anime::db()->item(2));
  }

  void searchSeasonFollowsPages() {
    const sync::SearchParams params{.year = 2024, .season = anime::SeasonName::Spring};
    network_.respond(200, searchPage({1}, 20));
    network_.respond(200, searchPage({2}));
    const QSignalSpy spy{Service::instance(), &Service::searchCompleted};

    Service::instance()->search(params);
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 2);
    const auto first = query(requests[0]);
    QCOMPARE(first.queryItemValue(u"filter[season]"_s), u"spring"_s);
    QCOMPARE(first.queryItemValue(u"filter[season_year]"_s), u"2024"_s);
    QCOMPARE(first.queryItemValue(u"sort"_s), u"-user_count"_s);
    QCOMPARE(query(requests[1]).queryItemValue(u"page[offset]"_s), u"20"_s);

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

    QTest::newRow("oauth") << test::FakeResponse{
        .status = 400,
        .body = R"({"error": "invalid_grant", "error_description": "Invalid credentials"})",
    } << u"Invalid credentials"_s;
    QTest::newRow("title and detail") << test::FakeResponse{
        .status = 422,
        .body = R"({"errors": [{"title": "Invalid", "detail": "Progress is too high"}]})",
    } << u"Invalid: Progress is too high"_s;
    QTest::newRow("detail") << test::FakeResponse{.status = 422,
                                                  .body = R"({"errors": [{"detail": "Too high"}]})"}
                            << u"Too high"_s;
    QTest::newRow("title") << test::FakeResponse{.status = 422,
                                                 .body = R"({"errors": [{"title": "Invalid"}]})"}
                           << u"Invalid"_s;
    QTest::newRow("ddos protection")
        << test::FakeResponse{.status = 429, .headers = {{"Server", "cloudflare"}}}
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

  void addListEntryAlreadyInList() {
    anime::db()->updateEntry(ListEntry{.animeId = 1, .watchedEpisodes = 1});
    sync::queue()->push(1, Field::Episode);
    network_.respond(
        422, R"({"errors": [{"title": "Invalid", "detail": "anime has already been taken"}]})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].method, "POST");
    QCOMPARE(requests[0].url.path(), u"/api/edge/library-entries"_s);
    QCOMPARE(sync::queue()->count(), 0);
  }

  void updateListEntry() {
    anime::db()->updateEntry(ListEntry{.id = 100, .animeId = 1, .watchedEpisodes = 6});
    sync::queue()->push(1, Field::Episode);
    network_.respond(200, R"({"data": {"id": "100", "attributes": {"progress": 6}}})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].method, "PATCH");
    QCOMPARE(requests[0].url.path(), u"/api/edge/library-entries/100"_s);
    QCOMPARE(requests[0].request.header(QNetworkRequest::ContentTypeHeader).toString(),
             sync::kitsu::kJsonApiMediaType);

    const auto data = QJsonDocument::fromJson(requests[0].body).object().value("data").toObject();
    QCOMPARE(data.value("id").toString(), u"100"_s);
    QCOMPARE(data.value("attributes").toObject(), (QJsonObject{{"progress", 6}}));
    QCOMPARE(sync::queue()->count(), 0);
  }

  void readdRemovedEntry() {
    anime::db()->updateEntry(ListEntry{.id = 100,
                                       .animeId = 1,
                                       .watchedEpisodes = 3,
                                       .status = anime::list::Status::Watching,
                                       .notes = "Notes"});
    sync::removeEntry(1);
    sync::saveEntry(
        ListEntry{.animeId = 1, .watchedEpisodes = 4, .status = anime::list::Status::Watching});
    network_.respond(200, R"({"data": {"id": "100", "attributes": {"progress": 4}}})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    // The removal wasn't sent yet, so the entry is replaced instead of added again
    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].method, "PATCH");
    QCOMPARE(requests[0].url.path(), u"/api/edge/library-entries/100"_s);

    const auto attributes = QJsonDocument::fromJson(requests[0].body)
                                .object()
                                .value("data")
                                .toObject()
                                .value("attributes")
                                .toObject();
    QCOMPARE(attributes.value("progress").toInt(), 4);
    QCOMPARE(attributes.value("notes").toString(), QString{});
    QVERIFY(attributes.value("ratingTwenty").isNull());
    QCOMPARE(sync::queue()->count(), 0);
  }

  void failedRefreshCompletesQueueItem() {
    anime::db()->updateEntry(ListEntry{.id = 100, .animeId = 1, .watchedEpisodes = 6});
    sync::queue()->push(1, Field::Episode);
    network_.respond(401, {});
    network_.respond(400, R"({"error": "invalid_grant"})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    QCOMPARE(network_.requests().size(), 2);
    QVERIFY(!taiga::accounts()->kitsuAuthenticated());
    QCOMPARE(sync::queue()->count(), 1);
    QCOMPARE(sync::queue()->currentItem()->retryCount, 1);

    // The queue isn't stuck waiting for the item
    taiga::accounts()->setKitsuAuthenticated(true);
    network_.respond(200, R"({"data": {"id": "100", "attributes": {"progress": 6}}})");
    sync::queue()->process();
    QVERIFY(waitForReplies());
    QCOMPARE(network_.requests().size(), 3);
    QCOMPARE(sync::queue()->count(), 0);
  }

private:
  static QUrlQuery query(const test::FakeRequest& request) {
    return QUrlQuery{request.url};
  }

  bool waitForReplies() const {
    return QTest::qWaitFor([this] { return !network_.hasPendingReplies(); });
  }

  test::DataFolder dataFolder_;
  test::FakeNetwork network_;
};

QTEST_GUILESS_MAIN(KitsuTest)
#include "kitsu_test.moc"
