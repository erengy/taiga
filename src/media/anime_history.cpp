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

#include "anime_history.hpp"

#include <QCoreApplication>
#include <QSqlDatabase>
#include <algorithm>
#include <format>

#include "base/file.hpp"
#include "base/string.hpp"

namespace anime {

History::History(QObject* parent) : QObject{parent} {}

bool History::exists() const {
  auto db = QSqlDatabase::database();
  if (!db.open()) return false;

  const bool tableExists = db.tables().contains("history");

  db.close();

  return tableExists;
}

void History::init() {
  if (!exists()) {
    createTable();
    return;
  }

  readItems();
}

void History::add(const int animeId, const int episode, const std::time_t time) {
  add({HistoryItem{.animeId = animeId, .episode = episode, .time = time}});
}

void History::add(const QList<HistoryItem>& items) {
  if (items.isEmpty()) return;

  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  QSqlQuery q{db};
  if (!q.prepare(sql("insertHistory"))) {
    db.close();
    return;
  }

  db.transaction();
  for (auto item : items) {
    bindItemToQuery(item, q);
    q.exec();
    item.id = q.lastInsertId().toInt();
    items_.append(item);
  }
  db.commit();

  db.close();

  emit changed();
}

void History::remove(const int id) {
  auto db = QSqlDatabase::database();
  if (db.open()) {
    QSqlQuery q{db};
    q.prepare("DELETE FROM history WHERE id = :id");
    q.bindValue(":id", id);
    q.exec();
    db.close();
  }

  const auto it = std::ranges::find(items_, id, &HistoryItem::id);
  if (it != items_.end()) items_.erase(it);

  emit changed();
}

void History::clear() {
  auto db = QSqlDatabase::database();
  if (db.open()) {
    QSqlQuery q{db};
    q.exec("DELETE FROM history");
    db.close();
  }

  items_.clear();

  emit changed();
}

const QList<HistoryItem>& History::items() const {
  return items_;
}

QString History::sql(const QString& name) const {
  return base::readFile(u":/sql/%1.sql"_s.arg(name));
}

void History::createTable() {
  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  if (!db.tables().contains("history")) {
    QSqlQuery q{db};
    q.exec(sql("createHistory"));
  }

  db.close();
}

void History::readItems() {
  auto db = QSqlDatabase::database();
  if (!db.open()) return;

  QSqlQuery q{db};
  if (q.exec("SELECT * FROM history ORDER BY id ASC")) {
    while (q.next()) {
      items_.append(itemFromQuery(q));
    }
  }

  db.close();
}

void History::bindItemToQuery(const HistoryItem& item, QSqlQuery& q) const {
  q.bindValue(":anime_id", item.animeId);
  q.bindValue(":episode", item.episode);
  q.bindValue(":time", static_cast<qlonglong>(item.time));
}

HistoryItem History::itemFromQuery(const QSqlQuery& q) const {
  return {
      .id = q.value("id").toInt(),
      .animeId = q.value("anime_id").toInt(),
      .episode = q.value("episode").toInt(),
      .time = static_cast<std::time_t>(q.value("time").toLongLong()),
  };
}

History* history() {
  static auto instance = new History{qApp};
  return instance;
}

}  // namespace anime
