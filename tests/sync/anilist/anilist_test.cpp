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

#include "sync/anilist/anilist.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>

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
using sync::anilist::Service;

namespace {

QByteArray searchPage(const QList<int>& ids, const bool hasNextPage) {
  QJsonArray media;
  for (const int id : ids) media.append(QJsonObject{{"id", id}});
  const QJsonObject page{
      {"media", media},
      {"pageInfo", QJsonObject{{"hasNextPage", hasNextPage}}},
  };
  return QJsonDocument{QJsonObject{{"data", QJsonObject{{"Page", page}}}}}.toJson();
}

}  // namespace

class AniListTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    taiga::setNetwork(&network_);
    anime::db()->init();
    sync::queue()->init();
    sync::settings::setService("anilist");
    taiga::accounts()->setAnilistToken("token");
    taiga::accounts()->setAnilistUsername("user");
  }

  void init() {
    network_.reset();
    while (!anime::db()->entries().isEmpty()) {
      anime::db()->deleteEntry(anime::db()->entries().firstKey());
    }
    sync::queue()->clear();
    taiga::accounts()->setAnilistAuthenticated(true);
  }

  void cleanup() {
    QVERIFY(waitForReplies());
  }

  void authenticateUser() {
    taiga::accounts()->setAnilistAuthenticated(false);
    network_.respond(200, R"({"data": {"Viewer": {"name": "user2", )"
                          R"("mediaListOptions": {"scoreFormat": "POINT_5"}}}})");
    network_.respond(200, R"({"data": {"MediaListCollection": {"lists": []}}})");

    Service::instance()->authenticateUser();
    QVERIFY(waitForReplies());

    QVERIFY(taiga::accounts()->anilistAuthenticated());
    QCOMPARE(taiga::accounts()->anilistUsername(), "user2");
    QCOMPARE(taiga::accounts()->anilistRatingSystem(), "POINT_5");

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 2);
    QCOMPARE(requests[0].method, "POST");
    QCOMPARE(requests[0].request.rawHeader("Authorization"), "Bearer token");
    QVERIFY(body(requests[0]).value("query").toString().contains(u"Viewer"_s));

    // Then synchronizes
    QCOMPARE(variables(requests[1]), (QJsonObject{{"userName", "user2"}}));

    taiga::accounts()->setAnilistUsername("user");
  }

  void fetchAnimeNotFound() {
    anime::db()->updateItem(Anime{.id = 1});
    network_.respond(404, R"({"errors": [{"message": "Not Found.", "status": 404}]})");

    Service::instance()->fetchAnime(1);
    QVERIFY(waitForReplies());

    QCOMPARE(network_.requests().size(), 1);
    QCOMPARE(variables(network_.requests().at(0)), (QJsonObject{{"id", 1}}));
    QVERIFY(!anime::db()->item(1));
  }

  void searchByText() {
    const sync::SearchParams params{.text = u"fma"_s, .type = anime::Type::Tv};
    network_.respond(200, searchPage({1, 2}, true));
    const QSignalSpy spy{Service::instance(), &Service::searchCompleted};

    Service::instance()->search(params);
    QVERIFY(waitForReplies());

    // Only season results are paged through
    QCOMPARE(network_.requests().size(), 1);
    const auto vars = variables(network_.requests().at(0));
    QCOMPARE(vars.value("query").toString(), u"fma"_s);
    QCOMPARE(vars.value("format").toString(), u"TV"_s);
    QCOMPARE(vars.value("sort").toArray(), QJsonArray{u"SEARCH_MATCH"_s});

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<QList<int>>(), (QList<int>{1, 2}));
    QVERIFY(anime::db()->item(2));
  }

  void searchSeasonFollowsPages() {
    const sync::SearchParams params{.year = 2024, .season = anime::SeasonName::Spring};
    network_.respond(200, searchPage({1}, true));
    network_.respond(200, searchPage({2}, false));
    const QSignalSpy spy{Service::instance(), &Service::searchCompleted};

    Service::instance()->search(params);
    QVERIFY(waitForReplies());

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 2);
    const auto first = variables(requests[0]);
    QCOMPARE(first.value("season").toString(), u"SPRING"_s);
    QCOMPARE(first.value("seasonYear").toInt(), 2024);
    QCOMPARE(first.value("page").toInt(), 1);
    const auto second = variables(requests[1]);
    QCOMPARE(second.value("page").toInt(), 2);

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

    QTest::newRow("message") << test::FakeResponse{.status = 400,
                                                   .body = R"({"errors": [{"message": "Bad"}]})"}
                             << u"Bad"_s;
    QTest::newRow("first non-empty message") << test::FakeResponse{
        .status = 400,
        .body = R"({"errors": [{"message": ""}, {"message": "Bad"}]})",
    } << u"Bad"_s;
    QTest::newRow("validation") << test::FakeResponse{
        .status = 400,
        .body = R"({"errors": [{"message": "validation", )"
                R"("validation": {"score": ["The score is too high."]}}]})",
    } << u"Validation error: The score is too high."_s;
    QTest::newRow("invalid token")
        << test::FakeResponse{.status = 400,
                              .body = R"({"errors": [{"message": "Invalid token"}]})"}
        << u"Access token has expired. Please re-authorize your account via Settings."_s;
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

  void fetchListEntries() {
    anime::db()->updateEntry(ListEntry{.animeId = 3});
    network_.respond(200, R"({"data": {"MediaListCollection": {"lists": [)"
                          R"({"entries": [{"id": 100, "status": "CURRENT", "progress": 5, )"
                          R"("media": {"id": 1, "episodes": 12}}]}, )"
                          R"({"entries": [{"id": 200, "status": "COMPLETED", )"
                          R"("media": {"id": 2}}]}]}}})");
    const QSignalSpy spy{Service::instance(), &Service::listEntriesFetched};

    Service::instance()->fetchListEntries();
    QVERIFY(waitForReplies());

    QCOMPARE(network_.requests().size(), 1);
    QCOMPARE(variables(network_.requests().at(0)), (QJsonObject{{"userName", "user"}}));
    QCOMPARE(spy.count(), 1);
    const auto* entry = anime::db()->entry(1);
    QVERIFY(entry);
    QCOMPARE(entry->id, 100);
    QCOMPARE(entry->watchedEpisodes, 5);
    const auto* item = anime::db()->item(1);
    QVERIFY(item);
    QCOMPARE(item->episodeCount, 12);
    QVERIFY(anime::db()->entry(2));
    QVERIFY(!anime::db()->entry(3));
  }

  void addListEntry() {
    anime::db()->updateEntry(ListEntry{.animeId = 1, .watchedEpisodes = 1});
    sync::queue()->push(1, Field::Episode);
    network_.respond(200,
                     R"({"data": {"SaveMediaListEntry": )"
                     R"({"id": 100, "status": "CURRENT", "progress": 1, "media": {"id": 1}}}})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    QCOMPARE(network_.requests().size(), 1);
    QCOMPARE(variables(network_.requests().at(0)), (QJsonObject{{"mediaId", 1}, {"progress", 1}}));
    QCOMPARE(sync::queue()->count(), 0);
    const auto* entry = anime::db()->entry(1);
    QVERIFY(entry);
    QCOMPARE(entry->id, 100);
  }

  void updateListEntry() {
    anime::db()->updateEntry(ListEntry{.id = 100, .animeId = 1, .watchedEpisodes = 6});
    sync::queue()->push(1, Field::Episode);
    network_.respond(200,
                     R"({"data": {"SaveMediaListEntry": )"
                     R"({"id": 100, "status": "CURRENT", "progress": 6, "media": {"id": 1}}}})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    QCOMPARE(network_.requests().size(), 1);
    QCOMPARE(variables(network_.requests().at(0)),
             (QJsonObject{{"id", 100}, {"mediaId", 1}, {"progress", 6}}));
    QCOMPARE(sync::queue()->count(), 0);
  }

  void updateListEntryFails() {
    anime::db()->updateEntry(ListEntry{.id = 100, .animeId = 1, .watchedEpisodes = 6});
    sync::queue()->push(1, Field::Episode);
    network_.respond(500, {});

    sync::queue()->process();
    QVERIFY(waitForReplies());

    QCOMPARE(sync::queue()->count(), 1);
    QCOMPARE(sync::queue()->currentItem()->retryCount, 1);
  }

  void deleteListEntry() {
    anime::db()->updateEntry(ListEntry{.id = 100, .animeId = 1, .pendingDelete = true});
    sync::queue()->pushDelete(1);
    network_.respond(200, R"({"data": {"DeleteMediaListEntry": {"deleted": true}}})");

    sync::queue()->process();
    QVERIFY(waitForReplies());

    QCOMPARE(network_.requests().size(), 1);
    const auto& request = network_.requests().at(0);
    QVERIFY(body(request).value("query").toString().contains(u"DeleteMediaListEntry"_s));
    QCOMPARE(variables(request), (QJsonObject{{"id", 100}}));
    QCOMPARE(sync::queue()->count(), 0);
    QVERIFY(!anime::db()->entry(1));
  }

private:
  static QJsonObject body(const test::FakeRequest& request) {
    return QJsonDocument::fromJson(request.body).object();
  }

  static QJsonObject variables(const test::FakeRequest& request) {
    return body(request).value("variables").toObject();
  }

  bool waitForReplies() const {
    return QTest::qWaitFor([this] { return !network_.hasPendingReplies(); });
  }

  test::DataFolder dataFolder_;
  test::FakeNetwork network_;
};

QTEST_GUILESS_MAIN(AniListTest)
#include "anilist_test.moc"
