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

#include "settings.hpp"

#include <QString>

#include "base/string.hpp"
#include "media/anime_list.hpp"
#include "taiga/settings_store.hpp"

namespace gui::settings {

bool closeToTray() {
  return taiga::settingsStore()->value(kCloseToTray, true).toBool();
}

Qt::ColorScheme colorScheme() {
  const auto scheme = taiga::settingsStore()->value(kColorScheme, u"system"_s).toString();
  if (scheme == u"light") return Qt::ColorScheme::Light;
  if (scheme == u"dark") return Qt::ColorScheme::Dark;
  return Qt::ColorScheme::Unknown;
}

bool hideNsfw() {
  return taiga::settingsStore()->value(kHideNsfw, true).toBool();
}

bool startInTray() {
  return taiga::settingsStore()->value(kStartInTray, false).toBool();
}

anime::list::Status startupListStatus() {
  return static_cast<anime::list::Status>(
      taiga::settingsStore()->value(kStartupListStatus,
                                    static_cast<int>(anime::list::Status::Watching))
          .toInt());
}

void setStartupListStatus(const anime::list::Status status) {
  taiga::settingsStore()->setValue(kStartupListStatus, static_cast<int>(status));
}

std::string style() {
#ifdef Q_OS_WINDOWS
  // Fusion is more consistent than the Windows 11 style.
  const auto defaultStyle = u"fusion"_s;
#else
  const auto defaultStyle = QString{kStyleSystem};
#endif
  return taiga::settingsStore()->value(kStyle, defaultStyle).toString().toStdString();
}

void setCloseToTray(const bool enabled) {
  taiga::settingsStore()->setValue(kCloseToTray, enabled);
}

void setColorScheme(const Qt::ColorScheme scheme) {
  const auto slug = [scheme]() -> std::string {
    switch (scheme) {
      default:
      case Qt::ColorScheme::Unknown:
        return "system";
      case Qt::ColorScheme::Light:
        return "light";
      case Qt::ColorScheme::Dark:
        return "dark";
    }
  }();
  taiga::settingsStore()->setValue(kColorScheme, slug);
}

void setHideNsfw(const bool enabled) {
  taiga::settingsStore()->setValue(kHideNsfw, enabled);
}

void setStartInTray(const bool enabled) {
  taiga::settingsStore()->setValue(kStartInTray, enabled);
}

void setStyle(const std::string& style) {
  taiga::settingsStore()->setValue(kStyle, style);
}

}  // namespace gui::settings
