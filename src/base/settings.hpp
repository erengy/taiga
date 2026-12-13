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

#include <QHash>
#include <QSettings>
#include <QString>
#include <QVariant>
#include <string_view>

namespace base {

class Settings {
  Q_DISABLE_COPY_MOVE(Settings)

protected:
  Settings() = default;

  virtual QString fileName() const = 0;

  // Called after `setValue` changes the stored value of `key`.
  virtual void onValueChanged([[maybe_unused]] QAnyStringView key) const {}

  QVariant value(QAnyStringView key) const;
  QVariant value(QAnyStringView key, const QVariant& defaultValue) const;
  void setValue(QAnyStringView key, const QVariant& value) const;
  void setValue(QAnyStringView key, const std::string_view value) const;

  QSettings settings() const;

private:
  mutable QHash<QString, QVariant> cache_;
};

}  // namespace base
