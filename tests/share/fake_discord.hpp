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

#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QLocalServer>
#include <QObject>
#include <QString>

#include "share/discord_ipc.hpp"

class QLocalSocket;

namespace test {

struct DiscordFrame {
  share::discord::ipc::Opcode opcode;
  QJsonObject json;
};

QByteArray encodeDiscordFrame(share::discord::ipc::Opcode opcode, const QByteArray& payload);
QByteArray encodeDiscordFrame(share::discord::ipc::Opcode opcode, const QJsonObject& json);

// Name of the socket that `share::discord::ipc::Client` connects to for `prefix` and `index`
QString discordSocketName(const QString& prefix, int index);

// Stands in for the IPC socket of the Discord desktop app. Records the frames it receives, and
// separately the commands among them.
class FakeDiscord final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(FakeDiscord)

public:
  explicit FakeDiscord(const QString& name);
  ~FakeDiscord() override = default;

  bool isListening() const;
  bool isConnected() const;
  int connections() const;
  const QList<DiscordFrame>& frames() const;
  const QList<QJsonObject>& commands() const;

  void send(share::discord::ipc::Opcode opcode, const QJsonObject& json);
  void sendRaw(const QByteArray& data);
  void sendReady();
  void disconnectClient();

private:
  void read(QLocalSocket& socket);

  QLocalServer server_;
  QLocalSocket* socket_ = nullptr;
  QByteArray buffer_;
  QList<DiscordFrame> frames_;
  QList<QJsonObject> commands_;
  int connections_ = 0;
};

}  // namespace test
