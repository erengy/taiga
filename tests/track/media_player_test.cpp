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

#include "track/media_player.hpp"

#include <QTest>
#include <algorithm>
#include <ranges>

using anisthesia::PlayerType;
using track::media::Player;

namespace {

std::vector<std::string> names(const std::vector<Player>& players) {
  return players | std::views::transform(&Player::name) | std::ranges::to<std::vector>();
}

}  // namespace

class MediaPlayerTest : public QObject {
  Q_OBJECT

private slots:
  void parsePlayersData() {
    std::vector<Player> players;
    QVERIFY(track::media::parsePlayersData(players));
    QVERIFY(std::ranges::any_of(
        players, [](const Player& player) { return player.type == PlayerType::Default; }));
    QVERIFY(std::ranges::any_of(
        players, [](const Player& player) { return player.type == PlayerType::WebBrowser; }));
  }

  void getEnabledPlayers() {
    std::vector<Player> players(3);
    players[0].name = "mpv";
    players[1].name = "VLC media player";
    players[2].name = "Firefox";
    players[2].type = PlayerType::WebBrowser;

    using Names = std::vector<std::string>;
    QCOMPARE(names(track::media::getEnabledPlayers(players, {}, true)),
             (Names{"mpv", "VLC media player", "Firefox"}));
    QCOMPARE(names(track::media::getEnabledPlayers(players, {}, false)),
             (Names{"mpv", "VLC media player"}));
    QCOMPARE(names(track::media::getEnabledPlayers(players, {"vlc MEDIA player"}, true)),
             (Names{"mpv", "Firefox"}));
  }
};

QTEST_APPLESS_MAIN(MediaPlayerTest)
#include "media_player_test.moc"
