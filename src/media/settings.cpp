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

#include <optional>
#include <string>

#include "base/string.hpp"
#include "media/anime.hpp"
#include "taiga/settings_store.hpp"

namespace anime::settings {

namespace {

// Titles are looked up often (e.g. sorting lists), and only `setTitleLanguage` changes it.
std::optional<TitleLanguage>& titleLanguageCache() {
  static std::optional<TitleLanguage> cache;
  return cache;
}

}  // namespace

TitleLanguage titleLanguage() {
  auto& cache = titleLanguageCache();
  if (!cache) {
    const auto language = taiga::settingsStore()->value(kTitleLanguage, u"romaji"_s).toString();
    if (language == u"english") {
      cache = TitleLanguage::English;
    } else if (language == u"native") {
      cache = TitleLanguage::Native;
    } else {
      cache = TitleLanguage::Romaji;
    }
  }
  return *cache;
}

void setTitleLanguage(const TitleLanguage language) {
  const auto slug = [language]() -> std::string {
    switch (language) {
      default:
      case TitleLanguage::Romaji:
        return "romaji";
      case TitleLanguage::English:
        return "english";
      case TitleLanguage::Native:
        return "native";
    }
  }();
  taiga::settingsStore()->setValue(kTitleLanguage, slug);
  titleLanguageCache() = language;
}

}  // namespace anime::settings
