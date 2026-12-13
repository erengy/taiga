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

#include "share/http.hpp"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <chrono>
#include <memory>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "share/settings.hpp"
#include "sync/settings.hpp"
#include "track/episode.hpp"
#include "track/media.hpp"
#include "track/update_session.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

namespace {

constexpr int kAnimeId = 1;

struct Request {
  QByteArray method;
  QByteArray path;
  QMap<QByteArray, QByteArray> headers;  // with lowercase names
  QJsonObject body;
};

// Receives webhook requests
class FakeServer final : public QObject {
  Q_OBJECT

public:
  FakeServer() {
    connect(&server_, &QTcpServer::newConnection, this, [this]() {
      while (auto* socket = server_.nextPendingConnection()) {
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { read(*socket); });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
      }
    });
    server_.listen(QHostAddress::LocalHost);
  }

  bool isListening() const {
    return server_.isListening();
  }

  QString url() const {
    return u"http://127.0.0.1:%1/hook"_s.arg(server_.serverPort());
  }

  QList<Request> requests;

private:
  void read(QTcpSocket& socket) {
    auto& buffer = buffers_[&socket];
    buffer += socket.readAll();

    const auto headerEnd = buffer.indexOf("\r\n\r\n");
    if (headerEnd < 0) return;

    Request request;
    const auto lines = buffer.first(headerEnd).split('\n');
    const auto requestLine = lines[0].trimmed().split(' ');
    request.method = requestLine.value(0);
    request.path = requestLine.value(1);
    for (const auto& line : lines.sliced(1)) {
      const auto separator = line.indexOf(':');
      if (separator > 0) {
        request.headers[line.first(separator).trimmed().toLower()] =
            line.sliced(separator + 1).trimmed();
      }
    }

    const auto length = request.headers.value("content-length").toInt();
    const auto body = buffer.sliced(headerEnd + 4);
    if (body.size() < length) return;

    request.body = QJsonDocument::fromJson(body.first(length)).object();
    requests.append(request);
    buffers_.remove(&socket);

    socket.write("HTTP/1.1 204 No Content\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
    socket.disconnectFromHost();
  }

  QTcpServer server_;
  QHash<QTcpSocket*, QByteArray> buffers_;
};

track::Episode makeEpisode(const std::string& number, const int animeId = kAnimeId) {
  track::Episode episode;
  episode.addElement(anitomy::ElementKind::Episode, number);
  episode.setAnimeId(animeId);
  return episode;
}

void play(const std::optional<track::Episode>& episode) {
  emit track::media::detection() -> currentEpisodeChanged(episode);
}

void setPrivate(const bool isPrivate) {
  anime::db()->updateEntry(ListEntry{
      .animeId = kAnimeId,
      .watchedEpisodes = 2,
      .status = anime::list::Status::Watching,
      .isPrivate = isPrivate,
  });
}

}  // namespace

class HttpTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    QVERIFY(server_.isListening());
    sync::settings::setService("anilist");
    anime::db()->init();
    anime::db()->updateItem(
        Anime{.id = kAnimeId, .episodeCount = 12, .titles = {.romaji = "Title"}});
  }

  void init() {
    setPrivate(false);
    share::settings::setEnabled(true);
    share::settings::setWebhookEnabled(true);
    share::settings::setWebhookUrl(server_.url().toStdString());
    share::settings::setWebhookHeaders({"Authorization: Bearer token", "User-Agent: Custom"});
    QCoreApplication::processEvents();

    webhook_ = std::make_unique<share::http::Webhook>(nullptr, 10ms);
    webhook_->init();
  }

  void cleanup() {
    webhook_.reset();
    QCoreApplication::processEvents();
    server_.requests.clear();
  }

  void playing() {
    play(makeEpisode("3"));
    QTRY_COMPARE(server_.requests.size(), 1);

    const auto& request = server_.requests[0];
    QCOMPARE(request.method, "POST");
    QCOMPARE(request.path, "/hook");
    QCOMPARE(request.headers.value("content-type"), "application/json");
    QCOMPARE(request.headers.value("authorization"), "Bearer token");
    QCOMPARE(request.headers.value("user-agent"), "Custom");

    const auto& body = request.body;
    QCOMPARE(body["event"].toString(), u"playing"_s);
    QCOMPARE(body["anime"]["id"].toInt(), kAnimeId);
    QCOMPARE(body["episode"]["number"].toInt(), 3);
    QCOMPARE(body["entry"]["progress"].toInt(), 2);
  }

  void quickChangesAreSentOnce() {
    play(makeEpisode("3"));
    play(makeEpisode("4"));
    QTRY_COMPARE(server_.requests.size(), 1);
    QTest::qWait(100);

    QCOMPARE(server_.requests.size(), 1);
    QCOMPARE(server_.requests[0].body.value("episode")["number"].toInt(), 4);
  }

  void samePlayingIsSentOnce() {
    play(makeEpisode("3"));
    QTRY_COMPARE(server_.requests.size(), 1);

    play(makeEpisode("3"));
    QTest::qWait(100);
    QCOMPARE(server_.requests.size(), 1);

    play(makeEpisode("4"));
    QTRY_COMPARE(server_.requests.size(), 2);
    QCOMPARE(server_.requests[1].body.value("episode")["number"].toInt(), 4);
  }

  void stopped() {
    play(makeEpisode("3"));
    QTRY_COMPARE(server_.requests.size(), 1);

    play(std::nullopt);
    QTRY_COMPARE(server_.requests.size(), 2);
    const auto& body = server_.requests[1].body;
    QCOMPARE(body["event"].toString(), u"stopped"_s);
    QCOMPARE(body["anime"]["id"].toInt(), kAnimeId);
    QCOMPARE(body["episode"]["number"].toInt(), 3);
  }

  void updated() {
    emit track::updateSession() -> stateChanged({
        .phase = track::UpdateState::Phase::Committed,
        .animeId = kAnimeId,
        .episode = 3,
    });
    QTRY_COMPARE(server_.requests.size(), 1);

    const auto& body = server_.requests[0].body;
    QCOMPARE(body["event"].toString(), u"updated"_s);
    QCOMPARE(body["episode"]["number"].toInt(), 3);
  }

  void otherUpdateStatesAreNotSent() {
    emit track::updateSession() -> stateChanged({
        .phase = track::UpdateState::Phase::Countdown,
        .animeId = kAnimeId,
        .episode = 3,
    });
    QTest::qWait(100);
    QVERIFY(server_.requests.isEmpty());
  }

  void unshareableAnimeIsNotSent() {
    setPrivate(true);
    play(makeEpisode("3"));
    play(makeEpisode("3", anime::kUnknownId));
    QTest::qWait(100);
    QVERIFY(server_.requests.isEmpty());
  }

  void makingPrivateStopsPlaying() {
    play(makeEpisode("3"));
    QTRY_COMPARE(server_.requests.size(), 1);

    setPrivate(true);
    QTRY_COMPARE(server_.requests.size(), 2);
    const auto& body = server_.requests[1].body;
    QCOMPARE(body["event"].toString(), u"stopped"_s);
    QVERIFY(!body.contains(u"anime"_s));
  }

  void disablingStopsPlaying() {
    play(makeEpisode("3"));
    QTRY_COMPARE(server_.requests.size(), 1);

    share::settings::setWebhookEnabled(false);
    QTRY_COMPARE(server_.requests.size(), 2);
    QCOMPARE(server_.requests[1].body["event"].toString(), u"stopped"_s);

    play(makeEpisode("4"));
    QTest::qWait(100);
    QCOMPARE(server_.requests.size(), 2);
  }

  void invalidUrl_data() {
    QTest::addColumn<QString>("url");

    QTest::newRow("empty") << QString{};
    QTest::newRow("no scheme") << u"127.0.0.1/hook"_s;
    QTest::newRow("other scheme") << u"ftp://127.0.0.1/hook"_s;
  }

  void invalidUrl() {
    QFETCH(const QString, url);

    share::settings::setWebhookUrl(url.toStdString());
    play(makeEpisode("3"));
    QTest::qWait(100);
    QVERIFY(server_.requests.isEmpty());
  }

private:
  test::DataFolder dataFolder_;
  FakeServer server_;
  std::unique_ptr<share::http::Webhook> webhook_;
};

QTEST_GUILESS_MAIN(HttpTest)
#include "http_test.moc"
