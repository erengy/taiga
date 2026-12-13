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

#include "path.hpp"

#include <QCoreApplication>
#include <QStandardPaths>
#include <format>
#include <optional>
#include <utility>

namespace taiga {

namespace {

std::optional<std::string>& dataPathOverride() {
  static std::optional<std::string> path;
  return path;
}

}  // namespace

std::string getDataPath() {
  if (const auto& path = dataPathOverride()) return *path;

#ifdef TAIGA_PORTABLE
  return std::format("{}/data", QCoreApplication::applicationDirPath().toStdString());
#else
  const auto location = QStandardPaths::standardLocations(QStandardPaths::AppDataLocation);
  return std::format("{}/data", location.first().toStdString());
#endif
}

void setDataPath(std::string path) {
  dataPathOverride() = std::move(path);
}

}  // namespace taiga
