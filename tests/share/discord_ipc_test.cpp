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

#include "share/discord_ipc.hpp"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTest>
#include <QUuid>
#include <QtEndian>
#include <chrono>

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;
using share::discord::ipc::Client;
using share::discord::ipc::Opcode;

namespace {

struct Frame {
  Opcode opcode;
  QJsonObject json;
};

QByteArray encodeFrame(const Opcode opcode, const QByteArray& payload) {
  QByteArray frame(8, Qt::Uninitialized);
  qToLittleEndian<qint32>(static_cast<qint32>(opcode), frame.data());
  qToLittleEndian<qint32>(static_cast<qint32>(payload.size()), frame.data() + 4);
  return frame + payload;
}

QByteArray encodeFrame(const Opcode opcode, const QJsonObject& json) {
  return encodeFrame(opcode, QJsonDocument{json}.toJson(QJsonDocument::Compact));
}

// Stands in for the Discord desktop app
class FakeDiscord final : public QObject {
  Q_OBJECT

public:
  explicit FakeDiscord(const QString& name) {
    connect(&server_, &QLocalServer::newConnection, this, [this]() {
      while (auto* socket = server_.nextPendingConnection()) {
        socket_ = socket;
        ++connections_;
        connect(socket, &QLocalSocket::readyRead, this, [this, socket]() { read(*socket); });
      }
    });
    server_.listen(name);
  }

  bool isListening() const {
    return server_.isListening();
  }

  int connections() const {
    return connections_;
  }

  bool isConnected() const {
    return socket_ && socket_->state() == QLocalSocket::ConnectedState;
  }

  const QList<Frame>& frames() const {
    return frames_;
  }

  void send(const Opcode opcode, const QJsonObject& json) {
    sendRaw(encodeFrame(opcode, json));
  }

  void sendRaw(const QByteArray& data) {
    socket_->write(data);
    socket_->flush();
  }

  void sendReady() {
    send(Opcode::Frame, {{"cmd", "DISPATCH"}, {"evt", "READY"}});
  }

  void disconnectClient() {
    socket_->disconnectFromServer();
  }

private:
  void read(QLocalSocket& socket) {
    buffer_ += socket.readAll();
    while (buffer_.size() >= 8) {
      const auto opcode = qFromLittleEndian<qint32>(buffer_.constData());
      const auto length = qFromLittleEndian<qint32>(buffer_.constData() + 4);
      if (buffer_.size() < 8 + length) break;
      const auto payload = buffer_.mid(8, length);
      buffer_.remove(0, 8 + length);
      frames_.append({static_cast<Opcode>(opcode), QJsonDocument::fromJson(payload).object()});
    }
  }

  QLocalServer server_;
  QLocalSocket* socket_ = nullptr;
  QByteArray buffer_;
  QList<Frame> frames_;
  int connections_ = 0;
};

}  // namespace

class DiscordIpcTest : public QObject {
  Q_OBJECT

private slots:
  void init() {
    // A unique name, so that the real Discord app is never involved
    prefix_ = u"taiga-test-%1-"_s.arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
  }

  void handshake() {
    FakeDiscord discord{socketName(0)};
    QVERIFY(discord.isListening());
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();

    QTRY_COMPARE(discord.frames().size(), 1);
    QCOMPARE(discord.frames()[0].opcode, Opcode::Handshake);
    QCOMPARE(discord.frames()[0].json, (QJsonObject{{"v", 1}, {"client_id", "123"}}));
    QVERIFY(!client.isReady());

    const QSignalSpy spy{&client, &Client::ready};
    discord.sendReady();
    QTRY_COMPARE(spy.count(), 1);
    QVERIFY(client.isReady());
  }

  void triesNextSocket() {
    const FakeDiscord discord{socketName(2)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();

    QTRY_COMPARE(discord.frames().size(), 1);
    QCOMPARE(discord.frames()[0].opcode, Opcode::Handshake);
  }

  void retriesUntilDiscordIsRunning() {
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTest::qWait(100);

    const FakeDiscord discord{socketName(0)};
    QTRY_COMPARE(discord.frames().size(), 1);
  }

  void sendCommand() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);

    // Dropped, because the handshake isn't complete yet
    client.sendCommand(u"BEFORE_READY"_s, {});

    const QSignalSpy spy{&client, &Client::ready};
    discord.sendReady();
    QTRY_COMPARE(spy.count(), 1);
    client.sendCommand(u"SET_ACTIVITY"_s, {{"pid", 1}});

    QTRY_COMPARE(discord.frames().size(), 2);
    const auto& frame = discord.frames()[1];
    QCOMPARE(frame.opcode, Opcode::Frame);
    QCOMPARE(frame.json["cmd"].toString(), u"SET_ACTIVITY"_s);
    QCOMPARE(frame.json["args"].toObject(), (QJsonObject{{"pid", 1}}));
    QVERIFY(!frame.json["nonce"].toString().isEmpty());
  }

  void framesSplitAcrossReads() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);

    const QSignalSpy spy{&client, &Client::ready};
    const auto frame = encodeFrame(Opcode::Frame, {{"cmd", "DISPATCH"}, {"evt", "READY"}});
    discord.sendRaw(frame.first(5));
    QTest::qWait(50);
    QCOMPARE(spy.count(), 0);
    discord.sendRaw(frame.sliced(5));
    QTRY_COMPARE(spy.count(), 1);
  }

  void ping() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);

    discord.send(Opcode::Ping, {{"value", 42}});
    QTRY_COMPARE(discord.frames().size(), 2);
    QCOMPARE(discord.frames()[1].opcode, Opcode::Pong);
    QCOMPARE(discord.frames()[1].json, (QJsonObject{{"value", 42}}));
  }

  void error() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);

    QSignalSpy spy{&client, &Client::errorReceived};
    discord.send(Opcode::Frame,
                 {{"evt", "ERROR"}, {"data", QJsonObject{{"code", 4002}, {"message", "Error"}}}});
    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst(), (QVariantList{4002, u"Error"_s}));
  }

  void reconnectsWhenDisconnected() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);
    discord.sendReady();
    QTRY_VERIFY(client.isReady());

    const QSignalSpy spy{&client, &Client::disconnected};
    discord.disconnectClient();
    QTRY_COMPARE(spy.count(), 1);
    QVERIFY(!client.isReady());

    QTRY_COMPARE(discord.connections(), 2);
    QTRY_COMPARE(discord.frames().size(), 2);
    QCOMPARE(discord.frames()[1].opcode, Opcode::Handshake);
  }

  void reconnectsAfterHandshakeTimeout() {
    const FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms, 100ms};
    client.open();

    QTRY_COMPARE(discord.connections(), 2);
  }

  void reconnectsAfterInvalidFrame() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);

    discord.sendRaw(encodeFrame(Opcode::Frame, QByteArray{}).replace(4, 4, "\xff\xff\xff\xff"));
    QTRY_COMPARE(discord.connections(), 2);
  }

  void invalidClientIdStopsRetrying() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);

    discord.send(Opcode::Close, {{"code", 4000}, {"message", "Invalid client ID"}});
    QTRY_VERIFY(!discord.isConnected());
    QTest::qWait(200);
    QCOMPARE(discord.connections(), 1);

    // Opening again tries again
    client.close();
    client.open();
    QTRY_COMPARE(discord.connections(), 2);
  }

  void close() {
    FakeDiscord discord{socketName(0)};
    Client client{u"123"_s, nullptr, prefix_, 50ms};
    client.open();
    QTRY_COMPARE(discord.frames().size(), 1);
    discord.sendReady();
    QTRY_VERIFY(client.isReady());

    client.close();
    QVERIFY(!client.isReady());
    QTRY_VERIFY(!discord.isConnected());
    QTest::qWait(200);
    QCOMPARE(discord.connections(), 1);
  }

private:
  QString socketName(const int index) const {
    const auto name = prefix_ + QString::number(index);
#ifdef Q_OS_WINDOWS
    return name;
#else
    for (const auto variable : {"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP"}) {
      if (const auto dir = qEnvironmentVariable(variable); !dir.isEmpty()) {
        return u"%1/%2"_s.arg(dir, name);
      }
    }
    return u"/tmp/%1"_s.arg(name);
#endif
  }

  QString prefix_;
};

QTEST_GUILESS_MAIN(DiscordIpcTest)
#include "discord_ipc_test.moc"
