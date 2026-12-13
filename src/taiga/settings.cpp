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

#include "base/string.hpp"
#include "taiga/settings_store.hpp"

namespace taiga::settings {

QNetworkProxy::ProxyType proxyType() {
  const auto type = settingsStore()->value(kProxyType, u"http"_s).toString();
  if (type == u"socks5") return QNetworkProxy::Socks5Proxy;
  return QNetworkProxy::HttpProxy;
}

std::string proxyHost() {
  return settingsStore()->value(kProxyHost).toString().toStdString();
}

int proxyPort() {
  return settingsStore()->value(kProxyPort, -1).toInt();
}

std::string proxyUsername() {
  return settingsStore()->value(kProxyUsername).toString().toStdString();
}

std::string proxyPassword() {
  return settingsStore()->value(kProxyPassword).toString().toStdString();
}

void setProxyType(const QNetworkProxy::ProxyType type) {
  const std::string slug = type == QNetworkProxy::Socks5Proxy ? "socks5" : "http";
  settingsStore()->setValue(kProxyType, slug);
}

void setProxyHost(const std::string& host) {
  settingsStore()->setValue(kProxyHost, host);
}

void setProxyPort(const int port) {
  settingsStore()->setValue(kProxyPort, port);
}

void setProxyUsername(const std::string& username) {
  settingsStore()->setValue(kProxyUsername, username);
}

void setProxyPassword(const std::string& password) {
  settingsStore()->setValue(kProxyPassword, password);
}

}  // namespace taiga::settings
