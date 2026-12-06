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

#include "track/update_decision.hpp"

#include <QTest>
#include <optional>

#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "track/episode.hpp"

using Action = track::UpdateDecision::Action;
using Reason = track::UpdateDecision::Reason;
using anime::list::Status;

namespace {

track::Episode makeEpisode(const std::vector<std::string>& numbers) {
  track::Episode episode;
  for (const auto& number : numbers) {
    episode.addElement(anitomy::ElementKind::Episode, number);
  }
  return episode;
}

}  // namespace

class UpdateDecisionTest : public QObject {
  Q_OBJECT

private slots:
  void watchedEpisodeNumber() {
    const Anime series{.episodeCount = 12};
    const Anime movie{.episodeCount = 1};

    QCOMPARE(track::watchedEpisodeNumber(makeEpisode({"3"}), series), 3);
    QCOMPARE(track::watchedEpisodeNumber(makeEpisode({"3", "5"}), series), 5);
    QCOMPARE(track::watchedEpisodeNumber(makeEpisode({}), series), std::nullopt);
    QCOMPARE(track::watchedEpisodeNumber(makeEpisode({}), movie), 1);
    QCOMPARE(track::watchedEpisodeNumber(makeEpisode({"0"}), series), std::nullopt);
  }

  void decideUpdate_data() {
    QTest::addColumn<std::vector<std::string>>("numbers");
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<std::optional<ListEntry>>("entry");
    QTest::addColumn<bool>("outsideLibrary");
    QTest::addColumn<Action>("action");
    QTest::addColumn<Reason>("reason");

    using Numbers = std::vector<std::string>;
    const auto watching = [](const int watched) {
      return std::make_optional(
          ListEntry{.animeId = 1, .watchedEpisodes = watched, .status = Status::Watching});
    };
    const std::optional<ListEntry> none;

    // clang-format off
    QTest::newRow("next episode")         << Numbers{"3"}      << 12 << watching(2) << false << Action::Allow   << Reason::None;
    QTest::newRow("not in list")          << Numbers{"1"}      << 12 << none        << false << Action::Allow   << Reason::None;
    QTest::newRow("unknown count")        << Numbers{"100"}    << 0  << watching(99) << false << Action::Allow  << Reason::None;
    QTest::newRow("range")                << Numbers{"3", "4"} << 12 << watching(2) << false << Action::Allow   << Reason::None;
    QTest::newRow("outside library")      << Numbers{"3"}      << 12 << watching(2) << true  << Action::Deny    << Reason::OutsideLibrary;
    QTest::newRow("no number")            << Numbers{}         << 12 << watching(2) << false << Action::Deny    << Reason::InvalidEpisode;
    QTest::newRow("over count")           << Numbers{"13"}     << 12 << watching(2) << false << Action::Deny    << Reason::InvalidEpisode;
    QTest::newRow("same episode")         << Numbers{"2"}      << 12 << watching(2) << false << Action::Deny    << Reason::AlreadyWatched;
    QTest::newRow("earlier episode")      << Numbers{"1"}      << 12 << watching(2) << false << Action::Deny    << Reason::AlreadyWatched;
    QTest::newRow("skips ahead")          << Numbers{"5"}      << 12 << watching(2) << false << Action::Confirm << Reason::SkipsAhead;
    QTest::newRow("range skips ahead")    << Numbers{"4", "5"} << 12 << watching(2) << false << Action::Confirm << Reason::SkipsAhead;
    QTest::newRow("movie")                << Numbers{}         << 1  << none        << false << Action::Allow   << Reason::None;
    QTest::newRow("movie, watched")       << Numbers{}         << 1  << watching(1) << false << Action::Allow   << Reason::None;
    QTest::newRow("completed")            << Numbers{"1"}      << 12 << std::make_optional(ListEntry{.animeId = 1, .watchedEpisodes = 12, .status = Status::Completed}) << false << Action::Deny << Reason::AlreadyWatched;
    QTest::newRow("rewatching")           << Numbers{"1"}      << 12 << std::make_optional(ListEntry{.animeId = 1, .status = Status::Completed, .rewatching = true}) << false << Action::Allow << Reason::None;
    QTest::newRow("pending delete")       << Numbers{"1"}      << 12 << std::make_optional(ListEntry{.animeId = 1, .watchedEpisodes = 5, .status = Status::Watching, .pendingDelete = true}) << false << Action::Allow << Reason::None;
    // clang-format on
  }

  void decideUpdate() {
    QFETCH(const std::vector<std::string>, numbers);
    QFETCH(const int, episodeCount);
    QFETCH(const std::optional<ListEntry>, entry);
    QFETCH(const bool, outsideLibrary);
    QFETCH(const Action, action);
    QFETCH(const Reason, reason);

    const Anime item{.id = 1, .episodeCount = episodeCount};
    const auto decision =
        track::decideUpdate(makeEpisode(numbers), item, entry ? &*entry : nullptr, outsideLibrary);
    QCOMPARE(decision.action, action);
    QCOMPARE(decision.reason, reason);
  }
};

QTEST_APPLESS_MAIN(UpdateDecisionTest)
#include "update_decision_test.moc"
