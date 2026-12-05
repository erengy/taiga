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

#include "queue.hpp"

#include <QCoreApplication>
#include <QSqlDatabase>
#include <algorithm>
#include <chrono>
#include <format>

#include "base/file.hpp"
#include "base/string.hpp"
#include "compat/history.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list_utils.hpp"
#include "sync/service.hpp"
#include "taiga/accounts.hpp"
#include "taiga/path.hpp"
#include "taiga/settings.hpp"

namespace sync {

Queue::Queue(QObject* parent) : QObject{parent} {}

void Queue::init() {
  // Wait for changes to settle, so that edits made in a row are sent together.
  processTimer_ = new QTimer(this);
  processTimer_->setSingleShot(true);
  processTimer_->setInterval(std::chrono::seconds{10});
  connect(processTimer_, &QTimer::timeout, this, &Queue::processAutomatically);

  // Retry failed items and leftovers periodically.
  periodicTimer_ = new QTimer(this);
  periodicTimer_->setInterval(std::chrono::minutes{5});
  connect(periodicTimer_, &QTimer::timeout, this, &Queue::processAutomatically);
  periodicTimer_->start();

  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  const bool tableExists = db.tables().contains("queue");

  db.close();

  if (!tableExists) {
    createTable();
    migrateFromV1();
    return;
  }

  readItems();
}

void Queue::push(const int animeId, const anime::list::Fields dirty) {
  if (processing_ == animeId) modifiedWhileProcessing_ = true;

  const auto it = findItem(animeId);

  if (it != items_.end()) {
    it->dirty |= dirty;
    it->time = std::time(nullptr);
    persistItem(*it);
  } else {
    const QueueItem item{
        .animeId = animeId,
        .dirty = dirty,
        .time = std::time(nullptr),
    };
    items_.append(item);
    persistItem(item);
  }

  emit changed();

  if (!isUserAuthenticated()) {
    emit queuedWhileUnauthenticated(animeId);
  }

  if (processTimer_) processTimer_->start();
}

void Queue::pushDelete(const int animeId) {
  pop(animeId);
  push(animeId, {});
}

void Queue::pop(const int animeId) {
  const auto it = findItem(animeId);
  if (it == items_.end()) return;

  items_.erase(it);
  deleteItem(animeId);

  emit changed();
}

void Queue::process() {
  if (processing_ || items_.isEmpty()) return;

  const auto item = currentItem();
  if (!item) return;

  const auto entry = anime::db()->entry(item->animeId);
  if (!entry) {
    pop(item->animeId);
    process();
    return;
  }

  if (!isUserAuthenticated()) {
    authenticateUser();
    return;
  }

  processing_ = item->animeId;
  deleting_ = entry->pendingDelete;
  modifiedWhileProcessing_ = false;
  emit processing(item->animeId);

  if (entry->pendingDelete) {
    deleteListEntry(item->animeId);
  } else if (entry->id == anime::list::kUnknownId) {
    addListEntry(item->animeId, item->dirty);
  } else {
    updateListEntry(item->animeId, item->dirty);
  }
}

void Queue::complete(const bool success, const QString& error) {
  handleResult(success, error, nullptr);
}

void Queue::complete(const ListEntry& remote) {
  handleResult(true, {}, &remote);
}

void Queue::handleResult(const bool success, const QString& error, const ListEntry* remote) {
  if (!processing_) return;

  const int animeId = *processing_;
  processing_.reset();

  // On failure, record the retry.
  if (!success) {
    const auto it = findItem(animeId);
    if (it != items_.end()) {
      it->retryCount++;
      it->lastError = error.toStdString();
      persistItem(*it);
    }
    return;
  }

  // On success, reconcile the entry and update the row.
  reconcile(animeId, remote);
  const auto it = findItem(animeId);
  if (modifiedWhileProcessing_ && it != items_.end()) {
    it->retryCount = 0;
    it->lastError.clear();
    persistItem(*it);
    emit changed();
  } else {
    pop(animeId);
  }

  // Move on to the next item.
  process();
}

void Queue::reconcile(const int animeId, const ListEntry* remote) {
  const auto* local = anime::db()->entry(animeId);
  if (!local) return;

  if (deleting_) {
    if (local->pendingDelete) {
      anime::db()->deleteEntry(animeId);
    } else {
      // The entry was saved again while the request was in flight, so the server no longer has it.
      auto entry = *local;
      entry.id = anime::list::kUnknownId;
      anime::db()->updateEntry(entry);
    }
    return;
  }

  if (remote) {
    auto entry = *remote;
    if (modifiedWhileProcessing_) {
      // The response predates the local edits, so keep those.
      entry = *local;
      entry.id = remote->id;
    }
    anime::db()->updateEntry(entry);
  }
}

void Queue::setOptions(const Options& options) {
  options_ = options;
}

void Queue::processAutomatically() {
  if (!options_.enabled) return;
  if (!isUserAuthenticated() && !willAuthenticate()) return;

  process();
}

const QueueItem* Queue::currentItem() const {
  if (items_.isEmpty()) return nullptr;

  const auto it = std::ranges::min_element(items_, {}, &QueueItem::time);
  return &(*it);
}

int Queue::count() const {
  return items_.size();
}

bool Queue::hasItem(const int animeId) const {
  return findItem(animeId) != items_.end();
}

void Queue::clear() {
  auto db = QSqlDatabase::database();
  if (db.open()) {
    QSqlQuery q{db};
    q.exec("DELETE FROM queue");
    db.close();
  }

  items_.clear();

  emit changed();
}

QList<QueueItem>::iterator Queue::findItem(const int animeId) {
  return std::ranges::find(items_, animeId, &QueueItem::animeId);
}

QList<QueueItem>::const_iterator Queue::findItem(const int animeId) const {
  return std::ranges::find(items_, animeId, &QueueItem::animeId);
}

QString Queue::sql(const QString& name) const {
  return base::readFile(u":/sql/%1.sql"_s.arg(name));
}

void Queue::createTable() {
  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  if (!db.tables().contains("queue")) {
    QSqlQuery q{db};
    q.exec(sql("createQueue"));
  }

  db.close();
}

void Queue::readItems() {
  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  QSqlQuery q{db};
  if (q.exec("SELECT * FROM queue ORDER BY time ASC")) {
    while (q.next()) {
      items_.append(itemFromQuery(q));
    }
  }

  db.close();
}

void Queue::persistItem(const QueueItem& item) {
  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  QSqlQuery q{db};
  if (q.prepare(sql("insertQueue"))) {
    bindItemToQuery(item, q);
    q.exec();
  }

  db.close();
}

void Queue::deleteItem(const int animeId) {
  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  QSqlQuery q{db};
  q.prepare("DELETE FROM queue WHERE anime_id = :anime_id");
  q.bindValue(":anime_id", animeId);
  q.exec();

  db.close();
}

void Queue::bindItemToQuery(const QueueItem& item, QSqlQuery& q) const {
  q.bindValue(":anime_id", item.animeId);
  q.bindValue(":dirty", item.dirty.toInt());
  q.bindValue(":time", static_cast<qlonglong>(item.time));
  q.bindValue(":retry_count", item.retryCount);
  q.bindValue(":last_error", item.lastError.empty()
                                 ? QVariant()
                                 : QVariant(QString::fromStdString(item.lastError)));
}

QueueItem Queue::itemFromQuery(const QSqlQuery& q) const {
  QueueItem item{
      .animeId = q.value("anime_id").toInt(),
      .dirty = anime::list::Fields::fromInt(q.value("dirty").toInt()),
      .time = static_cast<std::time_t>(q.value("time").toLongLong()),
      .retryCount = q.value("retry_count").toInt(),
  };

  if (!q.value("last_error").isNull()) {
    item.lastError = q.value("last_error").toString().toStdString();
  }

  return item;
}

void Queue::migrateFromV1() {
  const auto path = []() {
    const auto service = taiga::settings()->syncService();
    return std::format("{}/v1/user/{}@{}/history.xml", taiga::getDataPath(),
                       taiga::accounts()->serviceUsername(service), service);
  }();

  for (const auto& item : compat::v1::readQueue(path)) {
    if (item.deleteEntry) {
      anime::list::remove(item.animeId);
      continue;
    }

    const auto* previous = anime::db()->entry(item.animeId);
    anime::list::Entry entry = previous ? *previous : anime::list::Entry{.animeId = item.animeId};

    if (item.episode) entry.watchedEpisodes = *item.episode;
    if (item.score) entry.score = *item.score;
    if (item.status) entry.status = *item.status;
    if (item.rewatching) entry.rewatching = *item.rewatching;
    if (item.rewatchedTimes) entry.rewatchedTimes = *item.rewatchedTimes;
    if (item.notes) entry.notes = *item.notes;
    if (item.dateStarted) entry.dateStarted = *item.dateStarted;
    if (item.dateCompleted) entry.dateCompleted = *item.dateCompleted;

    anime::list::save(entry);
  }
}

Queue* queue() {
  static auto instance = new Queue{qApp};
  return instance;
}

}  // namespace sync
