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
#include <QList>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QPair>
#include <QUrl>

namespace test {

struct FakeRequest {
  QByteArray method;
  QUrl url;
  QNetworkRequest request;
  QByteArray body;
};

struct FakeResponse {
  int status = 200;
  QByteArray body;
  QList<QPair<QByteArray, QByteArray>> headers;
};

// Answers requests with queued responses, in order, instead of sending them. Requests without a
// response fail as if the connection was refused. Install it with `taiga::setNetwork`.
class FakeNetwork final : public QNetworkAccessManager {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(FakeNetwork)

public:
  explicit FakeNetwork(QObject* parent = nullptr);

  void respond(FakeResponse response);
  void respond(int status, const QByteArray& body);

  // Forgets the requests and responses of previous tests
  void reset();

  bool hasPendingReplies() const;
  const QList<FakeRequest>& requests() const;

protected:
  QNetworkReply* createRequest(Operation operation, const QNetworkRequest& request,
                               QIODevice* outgoingData) override;

private:
  QList<FakeRequest> requests_;
  QList<FakeResponse> responses_;
  int pendingReplies_ = 0;
};

}  // namespace test
