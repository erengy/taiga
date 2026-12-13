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

#include "fake_network.hpp"

#include <QNetworkReply>
#include <QTimer>
#include <algorithm>
#include <optional>

using namespace Qt::Literals::StringLiterals;

namespace test {

namespace {

QByteArray methodName(const QNetworkAccessManager::Operation operation,
                      const QNetworkRequest& request) {
  switch (operation) {
    case QNetworkAccessManager::HeadOperation:
      return "HEAD";
    case QNetworkAccessManager::GetOperation:
      return "GET";
    case QNetworkAccessManager::PutOperation:
      return "PUT";
    case QNetworkAccessManager::PostOperation:
      return "POST";
    case QNetworkAccessManager::DeleteOperation:
      return "DELETE";
    case QNetworkAccessManager::CustomOperation:
      return request.attribute(QNetworkRequest::CustomVerbAttribute).toByteArray();
    case QNetworkAccessManager::UnknownOperation:
      break;
  }
  return {};
}

// The errors that Qt reports for these statuses
QNetworkReply::NetworkError errorFromStatus(const int status) {
  switch (status) {
    case 401:
      return QNetworkReply::AuthenticationRequiredError;
    case 403:
      return QNetworkReply::ContentAccessDenied;
    case 404:
      return QNetworkReply::ContentNotFoundError;
    case 500:
      return QNetworkReply::InternalServerError;
    case 503:
      return QNetworkReply::ServiceUnavailableError;
    default:
      if (status >= 500) return QNetworkReply::UnknownServerError;
      if (status >= 400) return QNetworkReply::UnknownContentError;
      return QNetworkReply::NoError;
  }
}

class FakeReply final : public QNetworkReply {
  Q_OBJECT

public:
  FakeReply(const QNetworkAccessManager::Operation operation, const QNetworkRequest& request,
            const FakeResponse* response, QObject* parent)
      : QNetworkReply{parent} {
    setOperation(operation);
    setRequest(request);
    setUrl(request.url());
    open(QIODevice::ReadOnly | QIODevice::Unbuffered);

    if (!response) {
      setError(ConnectionRefusedError, u"Connection refused"_s);
      return;
    }

    setAttribute(QNetworkRequest::HttpStatusCodeAttribute, response->status);
    for (const auto& [name, value] : response->headers) {
      setRawHeader(name, value);
    }
    if (const auto error = errorFromStatus(response->status); error != NoError) {
      setError(error, u"HTTP status %1"_s.arg(response->status));
    }
    data_ = response->body;
  }

  void abort() override {}

  qint64 bytesAvailable() const override {
    return data_.size() - offset_ + QIODevice::bytesAvailable();
  }

  bool isSequential() const override {
    return true;
  }

  void finish() {
    setFinished(true);
    if (error() != NoError) emit errorOccurred(error());
    emit metaDataChanged();
    if (!data_.isEmpty()) emit readyRead();
    emit finished();
  }

protected:
  qint64 readData(char* data, const qint64 maxSize) override {
    const auto size = std::min(maxSize, data_.size() - offset_);
    std::copy_n(data_.constData() + offset_, size, data);
    offset_ += size;
    return size;
  }

private:
  QByteArray data_;
  qint64 offset_ = 0;
};

}  // namespace

FakeNetwork::FakeNetwork(QObject* parent) : QNetworkAccessManager{parent} {
  setAutoDeleteReplies(true);
}

void FakeNetwork::respond(FakeResponse response) {
  responses_.append(std::move(response));
}

void FakeNetwork::respond(const int status, const QByteArray& body) {
  respond(FakeResponse{.status = status, .body = body});
}

void FakeNetwork::reset() {
  requests_.clear();
  responses_.clear();
}

bool FakeNetwork::hasPendingReplies() const {
  return pendingReplies_ > 0;
}

const QList<FakeRequest>& FakeNetwork::requests() const {
  return requests_;
}

QNetworkReply* FakeNetwork::createRequest(const Operation operation, const QNetworkRequest& request,
                                          QIODevice* outgoingData) {
  requests_.append(FakeRequest{
      .method = methodName(operation, request),
      .url = request.url(),
      .request = request,
      .body = outgoingData ? outgoingData->readAll() : QByteArray{},
  });

  const auto response =
      responses_.isEmpty() ? std::nullopt : std::make_optional(responses_.takeFirst());
  auto* reply = new FakeReply{operation, request, response ? &*response : nullptr, this};

  // Replies finish later, like real ones
  ++pendingReplies_;
  QTimer::singleShot(0, reply, [this, reply] {
    reply->finish();
    --pendingReplies_;
  });

  return reply;
}

}  // namespace test

#include "fake_network.moc"
