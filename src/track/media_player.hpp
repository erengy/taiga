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

#include <anisthesia.hpp>
#include <string>
#include <vector>

namespace track::media {

using Player = anisthesia::Player;

bool parsePlayersData(std::vector<Player>& players);

std::vector<Player> getEnabledPlayers(const std::vector<Player>& players,
                                      const std::vector<std::string>& disabledPlayers,
                                      bool streamingEnabled);

}  // namespace track::media
