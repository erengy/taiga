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

#include "fake_discord.hpp"

#include <QJsonDocument>
#include <QLocalSocket>
#include <QtEndian>

using namespace Qt::Literals::StringLiterals;
using share::discord::ipc::Opcode;

namespace test {

namespace {

constexpr int kHeaderSize = 8;

}  // namespace

QByteArray encodeDiscordFrame(const Opcode opcode, const QByteArray& payload) {
  QByteArray frame(kHeaderSize, Qt::Uninitialized);
  qToLittleEndian<qint32>(static_cast<qint32>(opcode), frame.data());
  qToLittleEndian<qint32>(static_cast<qint32>(payload.size()), frame.data() + 4);
  return frame + payload;
}

QByteArray encodeDiscordFrame(const Opcode opcode, const QJsonObject& json) {
  return encodeDiscordFrame(opcode, QJsonDocument{json}.toJson(QJsonDocument::Compact));
}

QString discordSocketName(const QString& prefix, const int index) {
  const auto name = prefix + QString::number(index);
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

FakeDiscord::FakeDiscord(const QString& name) {
  connect(&server_, &QLocalServer::newConnection, this, [this]() {
    while (auto* socket = server_.nextPendingConnection()) {
      socket_ = socket;
      buffer_.clear();
      ++connections_;
      connect(socket, &QLocalSocket::readyRead, this, [this, socket]() { read(*socket); });
    }
  });
  server_.listen(name);
}

bool FakeDiscord::isListening() const {
  return server_.isListening();
}

bool FakeDiscord::isConnected() const {
  return socket_ && socket_->state() == QLocalSocket::ConnectedState;
}

int FakeDiscord::connections() const {
  return connections_;
}

const QList<DiscordFrame>& FakeDiscord::frames() const {
  return frames_;
}

const QList<QJsonObject>& FakeDiscord::commands() const {
  return commands_;
}

void FakeDiscord::send(const Opcode opcode, const QJsonObject& json) {
  sendRaw(encodeDiscordFrame(opcode, json));
}

void FakeDiscord::sendRaw(const QByteArray& data) {
  socket_->write(data);
  socket_->flush();
}

void FakeDiscord::sendReady() {
  send(Opcode::Frame, {{"cmd", "DISPATCH"}, {"evt", "READY"}});
}

void FakeDiscord::disconnectClient() {
  socket_->disconnectFromServer();
}

void FakeDiscord::read(QLocalSocket& socket) {
  buffer_ += socket.readAll();
  while (buffer_.size() >= kHeaderSize) {
    const auto opcode = qFromLittleEndian<qint32>(buffer_.constData());
    const auto length = qFromLittleEndian<qint32>(buffer_.constData() + 4);
    if (buffer_.size() < kHeaderSize + length) break;
    const auto payload = buffer_.mid(kHeaderSize, length);
    buffer_.remove(0, kHeaderSize + length);
    const DiscordFrame frame{static_cast<Opcode>(opcode),
                             QJsonDocument::fromJson(payload).object()};
    if (frame.opcode == Opcode::Frame) commands_.append(frame.json);
    frames_.append(frame);
  }
}

}  // namespace test
