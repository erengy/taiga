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

#include <QLatin1StringView>
#include <QNetworkProxy>
#include <string>

// Settings that taiga owns, stored in settings.json
namespace taiga::settings {

inline constexpr QLatin1StringView kProxyHost{"network.proxy.host"};
inline constexpr QLatin1StringView kProxyPassword{"network.proxy.password"};
inline constexpr QLatin1StringView kProxyPort{"network.proxy.port"};
inline constexpr QLatin1StringView kProxyType{"network.proxy.type"};
inline constexpr QLatin1StringView kProxyUsername{"network.proxy.username"};

QNetworkProxy::ProxyType proxyType();
std::string proxyHost();
int proxyPort();
std::string proxyUsername();
std::string proxyPassword();

void setProxyType(QNetworkProxy::ProxyType type);
void setProxyHost(const std::string& host);
void setProxyPort(int port);
void setProxyUsername(const std::string& username);
void setProxyPassword(const std::string& password);

}  // namespace taiga::settings
