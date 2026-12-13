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

#include "settings_store.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QVariant>
#include <ranges>
#include <utility>

#include "base/string.hpp"
#include "taiga/path.hpp"

namespace taiga {

SettingsStore::SettingsStore(QObject* parent) : QObject{parent} {}

bool SettingsStore::exists() const {
  return QFile::exists(fileName());
}

std::vector<std::string> SettingsStore::stringList(QAnyStringView key) const {
  return value(key).toJsonArray().toVariantList() |
         std::views::transform([](const QVariant& v) { return v.toString().toStdString(); }) |
         std::ranges::to<std::vector>();
}

void SettingsStore::setStringList(QAnyStringView key, const std::vector<std::string>& list) const {
  setValue(key, QJsonArray::fromStringList(toStringList(list)));
}

void SettingsStore::observe(const QObject* context, std::initializer_list<QLatin1StringView> keys,
                            std::function<void()> callback) const {
  QSet<QString> observed;
  for (const auto key : keys) observed.insert(key);

  connect(this, &SettingsStore::changed, context,
          [observed = std::move(observed),
           callback = std::move(callback)](const QSet<QString>& changed) {
            if (changed.intersects(observed)) callback();
          });
}

QString SettingsStore::fileName() const {
  return u"%1/settings.json"_s.arg(getDataPath());
}

void SettingsStore::onValueChanged(QAnyStringView key) const {
  const bool scheduled = !changedKeys_.isEmpty();
  changedKeys_.insert(key.toString());
  if (scheduled) return;

  auto* self = const_cast<SettingsStore*>(this);
  QMetaObject::invokeMethod(
      self, [self] { emit self->changed(std::exchange(self->changedKeys_, {})); },
      Qt::QueuedConnection);
}

SettingsStore* settingsStore() {
  static auto instance = new SettingsStore{qApp};
  return instance;
}

}  // namespace taiga
