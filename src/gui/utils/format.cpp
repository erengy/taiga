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

#include "format.hpp"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <cmath>
#include <format>

#include "base/chrono.hpp"
#include "base/string.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_season.hpp"

namespace gui {

namespace {

class Format {
  Q_DECLARE_TR_FUNCTIONS(gui::Format)
};

}  // namespace

QString formatNumber(const int value, const QString& placeholder) {
  return value > 0 ? QString::number(value) : placeholder;
}

QString formatEpisodeLength(const int minutes, const QString& placeholder) {
  return minutes > 0 ? u"%1m"_s.arg(minutes) : placeholder;
}

QString formatEpisodeNumbers(const std::vector<std::string>& numbers, const QString& placeholder) {
  if (numbers.empty()) return placeholder;

  // Strip leading zeros (e.g. "01" -> "1")
  const auto normalize = [](const std::string& value) {
    if (value == "0") return value;  // leave "0" alone
    const auto pos = value.find_first_not_of('0');
    return pos == std::string::npos ? value : value.substr(pos);
  };

  const auto first = normalize(numbers.front());
  const auto last = normalize(numbers.back());

  if (first == last) return QString::fromStdString(first);

  return u"%1-%2"_s.arg(first).arg(last);
}

QString formatScore(const double value) {
  return u"%1%"_s.arg(value * 10.0, 0, 'g', 4);
}

QString formatDate(const base::Date& date, const QString& placeholder) {
  return date.ok() ? formatDate(QDate(date), placeholder) : placeholder;
}

QString formatDate(const QDate date, const QString& placeholder) {
  return date.isValid() ? QDate(date).toString(Qt::RFC2822Date) : placeholder;
}

QString formatFuzzyDate(const base::FuzzyDate& fuzzyDate, const QString& placeholder) {
  if (!fuzzyDate.year()) return placeholder;
  if (!fuzzyDate.month()) return QString::number(fuzzyDate.year());

  const QDate date(fuzzyDate.year(), fuzzyDate.month(), fuzzyDate.day() ? fuzzyDate.day() : 1);
  if (!date.isValid()) return placeholder;

  return fuzzyDate.day() ? date.toString(Qt::RFC2822Date) : date.toString(u"MMM yyyy"_s);
}

QString formatFuzzyDateRange(const base::FuzzyDate& from, const base::FuzzyDate& to,
                             const QString& placeholder) {
  if (from == to) return formatFuzzyDate(from, placeholder);
  return u"%1 to %2"_s.arg(formatFuzzyDate(from, placeholder), formatFuzzyDate(to, placeholder));
}

QString formatAsRelativeTime(const qint64 time, const QString& placeholder) {
  if (!time) return placeholder;

  const QDateTime datetime = QDateTime::fromSecsSinceEpoch(time);
  const QDateTime now = QDateTime::currentDateTimeUtc();
  const auto timeDiff = datetime.secsTo(now);
  const Duration duration(std::chrono::seconds{std::abs(timeDiff)});

  const QString str = [&duration]() {
    // clang-format off
    if (duration.seconds() < 90) {
      return Format::tr("a moment");
    }
    if (duration.minutes() < 45) {
      const auto n = std::lround(duration.minutes());
      return Format::tr("%n minute(s)", nullptr, n);
    }
    if (duration.hours() < 22) {
      const auto n = std::lround(duration.hours());
      return Format::tr("%n hour(s)", nullptr, n);
    }
    if (duration.days() < 25) {
      const auto n = std::lround(duration.days());
      return Format::tr("%n day(s)", nullptr, n);
    }
    if (duration.days() < 345) {
      const auto n = std::lround(duration.months());
      return Format::tr("%n month(s)", nullptr, n);
    }
    {
      const auto n = std::lround(duration.years());
      return Format::tr("%n year(s)", nullptr, n);
    }
    // clang-format on
  }();

  return timeDiff < 0 ? u"in %1"_s.arg(str) : u"%1 ago"_s.arg(str);
}

QString formatDuration(Duration duration) {
  const auto hours = static_cast<int>(duration.hours());
  duration = Duration(std::chrono::seconds{duration.seconds() % Duration::hours_t::period::num});

  const auto minutes = static_cast<int>(duration.minutes());
  duration = Duration(std::chrono::seconds{duration.seconds() % Duration::minutes_t::period::num});

  const auto seconds = duration.seconds();

  if (hours > 0) {
    return QString::fromStdString(std::format("{:0>2}:{:0>2}:{:0>2}", hours, minutes, seconds));
  } else {
    return QString::fromStdString(std::format("{:0>2}:{:0>2}", minutes, seconds));
  }
}

QString formatTimestamp(const qint64 time) {
  const QDateTime datetime = QDateTime::fromSecsSinceEpoch(time);
  return formatDate(datetime.date());
}

QString formatTransferProgress(const qint64 current, const qint64 total) {
  if (total > 0) {
    return u"%1%"_s.arg(static_cast<int>(100.0 * current / total));  // e.g. "45%"
  }
  return QLocale::system().formattedDataSize(current, 1);  // e.g. "1.2 MiB"
}

QString formatSeason(const anime::Season season, const QString& placeholder) {
  if (!season.hasName() && !season.hasYear()) return placeholder;
  if (!season.hasName()) {
    return u"%1"_s.arg(static_cast<int>(season.year));
  } else {
    return u"%1 %2"_s.arg(formatSeasonName(season.name)).arg(static_cast<int>(season.year));
  }
}

QString formatSeasonName(const anime::SeasonName name) {
  using enum anime::SeasonName;

  // clang-format off
  switch (name) {
    default:
    case Unknown: return "Unknown";
    case Winter: return "Winter";
    case Spring: return "Spring";
    case Summer: return "Summer";
    case Fall: return "Fall";
  }
  // clang-format on
}

QString formatStatus(const anime::Status value) {
  using enum anime::Status;

  // clang-format off
  switch (value) {
    case Unknown: return "Unknown";
    case Airing: return "Airing";
    case FinishedAiring: return "Finished";
    case NotYetAired: return "Not yet aired";
    default: return "";
  }
  // clang-format on
}

QString formatType(const anime::Type value) {
  using enum anime::Type;

  // clang-format off
  switch (value) {
    case Unknown: return "Unknown";
    case Tv: return "TV";
    case Ova: return "OVA";
    case Movie: return "Movie";
    case Special: return "Special";
    case Ona: return "ONA";
    case Music: return "Music";
    default: return "";
  }
  // clang-format on
}

QString formatListStatus(const anime::list::Status value) {
  using enum anime::list::Status;

  // clang-format off
  switch (value) {
    case NotInList: return "Not in list";
    case Watching: return "Watching";
    case Completed: return "Completed";
    case OnHold: return "Paused";
    case Dropped: return "Dropped";
    case PlanToWatch: return "Planning";
    default: return "";
  }
  // clang-format on
}

}  // namespace gui
