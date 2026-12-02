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

#include "recognition_cache.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSignalBlocker>
#ifdef Q_OS_WIN
#include <filesystem>
#endif
#include <format>

#include "media/anime_db.hpp"
#include "track/recognition.hpp"
#include "track/recognition_normalize.hpp"

namespace track::recognition {

namespace {

QString normalizedFolderPath(QString path) {
  path = QDir::fromNativeSeparators(path);
  // Resolving ".." lexically could select the wrong directory after a symlink.
  if (path.isEmpty() || QFileInfo{path}.isRelative() ||
      path.split(u'/').contains(QStringLiteral(".."))) {
    return {};
  }
  return QDir::cleanPath(path);
}

bool sameFolderPath(const QString& path, const QString& configured) {
  if (path == configured) return true;
#ifdef Q_OS_WIN
  if (path.compare(configured, Qt::CaseInsensitive) == 0) {
    // Windows directories can opt into case sensitivity.
    std::error_code error;
    return std::filesystem::equivalent(QFileInfo{path}.filesystemFilePath(),
                                       QFileInfo{configured}.filesystemFilePath(), error);
  }
#endif
  return false;
}

}  // namespace

Cache::Cache(QObject* parent) : QObject{parent} {
  connect(anime::db(), &anime::Database::itemUpdated, this, [this](const int id) {
    if (const auto* item = anime::db()->item(id)) {
      update(*item);
    }
  });
  connect(anime::db(), &anime::Database::itemDeleted, this,
          [this](int id) { updateFolder(id, {}); });
}

bool Cache::empty() const {
  return titles_.empty();
}

const std::optional<Cache::Data> Cache::find(const std::string& title) const {
  const auto it = titles_.find(title);
  if (it == titles_.end()) return std::nullopt;
  return it->second;
}

std::optional<int> Cache::findFolder(const std::string& path) const {
  if (path.empty() || folderById_.isEmpty()) return std::nullopt;

  const auto directory = normalizedFolderPath(QString::fromStdString(path));
  if (directory.isEmpty()) return std::nullopt;
  std::optional<int> match;
  for (const auto& [id, folder] : folderById_.asKeyValueRange()) {
    if (!sameFolderPath(directory, folder)) continue;
    if (match) return std::nullopt;
    match = id;
  }
  return match;
}

void Cache::updateFolder(int id, const QString& path) {
  if (folderById_.value(id) == path) return;
  if (path.isEmpty()) {
    folderById_.remove(id);
  } else {
    folderById_.insert(id, path);
  }
  emit foldersChanged();
}

void Cache::clear() {
  titles_.clear();
  folderById_.clear();
  initialized_ = false;
  emit foldersChanged();
}

void Cache::init() {
  if (initialized_ || anime::db()->items().isEmpty()) return;
  initialized_ = true;
  const QSignalBlocker blocker(this);

  for (const auto& item : anime::db()->items()) {
    add(item);
  }
}

void Cache::add(const anime::Details& item) {
  const auto add = [this, &item](const std::string& title, const float weight = 1.0f) {
    const auto normalized = normalize(title);
    if (normalized.empty()) return;

    auto& matches = titles_[normalized].matches;
    const auto it = matches.find(item.id);

    if (it != matches.end()) {
      auto& match = it->second;
      if (match.weight < weight) match.weight = weight;
    } else {
      matches.emplace(item.id, Data::Match{item.id, weight});
    }
  };

  // User-defined titles
  const auto* settings = anime::db()->settings(item.id);
  if (settings) {
    for (const auto& synonym : settings->synonyms) {
      add(synonym, 2.0f);
    }
  }

  // Main titles
  add(item.titles.romaji);
  add(item.titles.english);
  add(item.titles.japanese);

  // Main title + year
  if (item.dateStarted.year()) {
    const auto year = std::format("{}", item.dateStarted.year());
    if (!item.titles.romaji.contains(year)) {
      add(std::format("{} ({})", item.titles.romaji, year), 0.5f);
    }
  }

  // Synonyms
  for (const auto& synonym : item.titles.synonyms) {
    add(synonym, 0.5f);
  }

  const auto folder = settings ? QString::fromStdString(settings->folder) : QString{};
  updateFolder(item.id, normalizedFolderPath(folder));
}

void Cache::remove(const anime::Details& item) {
  for (auto& [_, data] : titles_) {
    data.matches.erase(item.id);
  }
}

void Cache::update(const anime::Details& item) {
  remove(item);
  add(item);
}

Cache* cache() {
  static auto instance = new Cache{qApp};
  return instance;
}

}  // namespace track::recognition
