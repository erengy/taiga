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

#include <QAnyStringView>
#include <QLatin1StringView>
#include <QObject>
#include <QSet>
#include <QString>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

#include "base/settings.hpp"

namespace taiga {

// The one store behind settings.json. It knows nothing about what the settings mean: each folder
// declares the keys it owns, with typed accessors, in its own `settings.hpp` (e.g.
// `track::settings`). Everything else, the GUI included, goes through those accessors.
class SettingsStore final : public QObject, public base::Settings {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(SettingsStore)

public:
  explicit SettingsStore(QObject* parent);

  bool exists() const;

  using base::Settings::setValue;
  using base::Settings::value;

  std::vector<std::string> stringList(QAnyStringView key) const;
  void setStringList(QAnyStringView key, const std::vector<std::string>& list) const;

  // Calls `callback` after any of `keys` changes, for as long as `context` exists.
  void observe(const QObject* context, std::initializer_list<QLatin1StringView> keys,
               std::function<void()> callback) const;

signals:
  // Emitted once per event loop iteration with the keys that were changed, as settings are often
  // changed together.
  void changed(const QSet<QString>& keys);

private:
  QString fileName() const override;
  void onValueChanged(QAnyStringView key) const override;

  mutable QSet<QString> changedKeys_;
};

SettingsStore* settingsStore();

}  // namespace taiga
