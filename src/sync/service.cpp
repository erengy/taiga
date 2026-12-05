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

#include "service.hpp"

#include <QCoreApplication>
#include <QMap>

#include "base/log.hpp"
#include "base/string.hpp"
#include "media/anime_db.hpp"
#include "sync/anilist/anilist.hpp"
#include "sync/anilist/anilist_utils.hpp"
#include "sync/kitsu/kitsu.hpp"
#include "sync/kitsu/kitsu_utils.hpp"
#include "sync/myanimelist/myanimelist.hpp"
#include "sync/myanimelist/myanimelist_utils.hpp"
#include "sync/queue.hpp"
#include "taiga/accounts.hpp"
#include "taiga/network.hpp"

namespace sync {

Service::Service(const ServiceId id) : QObject{qApp}, manager_{taiga::network()}, id_{id} {
  api_.setCommonHeaders(taiga::NetworkAccessManager::commonHeaders());

  connect(this, &Service::authenticationCompleted, this, &Service::onAuthenticationCompleted);
  connect(this, &Service::errorOccurred, this, &Service::logError);
}

ServiceId Service::id() const {
  return id_;
}

void Service::logError(const QString& message) {
  qCritical() << tagMessage(id_, message);
}

void Service::onAuthenticationCompleted(bool authenticated) {
  switch (id_) {
    case ServiceId::MyAnimeList:
      taiga::accounts()->setMyanimelistAuthenticated(authenticated);
      break;
    case ServiceId::Kitsu:
      taiga::accounts()->setKitsuAuthenticated(authenticated);
      break;
    case ServiceId::AniList:
      taiga::accounts()->setAnilistAuthenticated(authenticated);
      break;
    case ServiceId::Unknown:
      break;
  }

  if (authenticated && id_ == currentServiceId()) {
    synchronize();
  }
}

////////////////////////////////////////////////////////////////////////////////

namespace {

ServiceId& currentServiceIdRef() {
  static ServiceId instance = ServiceId::Unknown;
  return instance;
}

}  // namespace

ServiceId currentServiceId() {
  return currentServiceIdRef();
}

void setCurrentServiceId(const ServiceId serviceId) {
  currentServiceIdRef() = serviceId;
}

ServiceId serviceIdFromSlug(const QString& slug) {
  static const QMap<QString, ServiceId> services{
      {"myanimelist", ServiceId::MyAnimeList},
      {"kitsu", ServiceId::Kitsu},
      {"anilist", ServiceId::AniList},
  };
  return services.value(slug, ServiceId::Unknown);
}

QString serviceName(const ServiceId serviceId) {
  // clang-format off
  switch (serviceId) {
    case ServiceId::MyAnimeList: return "MyAnimeList";
    case ServiceId::Kitsu: return "Kitsu";
    case ServiceId::AniList: return "AniList";
    case ServiceId::Unknown: break;
  }
  // clang-format on
  return "Taiga";
}

QString serviceSlug(const ServiceId serviceId) {
  // clang-format off
  switch (serviceId) {
    case ServiceId::MyAnimeList: return "myanimelist";
    case ServiceId::Kitsu: return "kitsu";
    case ServiceId::AniList: return "anilist";
    case ServiceId::Unknown: break;
  }
  // clang-format on
  return "taiga";
}

QString tagMessage(const ServiceId serviceId, const QString& message) {
  return u"[%1] %2"_s.arg(serviceName(serviceId), message);
}

////////////////////////////////////////////////////////////////////////////////

void authenticateUser() {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      myanimelist::Service::instance()->authenticateUser();
      break;
    case ServiceId::Kitsu:
      kitsu::Service::instance()->authenticateUser();
      break;
    case ServiceId::AniList:
      anilist::Service::instance()->authenticateUser();
      break;
    case ServiceId::Unknown:
      break;
  }
}

void fetchAnime(const int id) {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      myanimelist::Service::instance()->fetchAnime(id);
      break;
    case ServiceId::Kitsu:
      kitsu::Service::instance()->fetchAnime(id);
      break;
    case ServiceId::AniList:
      anilist::Service::instance()->fetchAnime(id);
      break;
    case ServiceId::Unknown:
      break;
  }
}

void fetchListEntries() {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      myanimelist::Service::instance()->fetchListEntries();
      break;
    case ServiceId::Kitsu:
      kitsu::Service::instance()->fetchListEntries();
      break;
    case ServiceId::AniList:
      anilist::Service::instance()->fetchListEntries();
      break;
    case ServiceId::Unknown:
      break;
  }
}

void search(const SearchParams& params) {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      myanimelist::Service::instance()->search(params);
      break;
    case ServiceId::Kitsu:
      kitsu::Service::instance()->search(params);
      break;
    case ServiceId::AniList:
      anilist::Service::instance()->search(params);
      break;
    case ServiceId::Unknown:
      break;
  }
}

bool synchronize() {
  if (willAuthenticate()) {
    authenticateUser();
    return true;
  }

  if (!isUserAuthenticated()) {
    const auto username =
        taiga::accounts()->serviceUsername(serviceSlug(currentServiceId()).toStdString());
    if (username.empty()) return false;

    fetchListEntries();  // can fetch the list without authentication
    return true;
  }

  if (queue()->count() > 0) {
    queue()->process();
  } else {
    fetchListEntries();
  }

  return true;
}

void addListEntry(const int id, const anime::list::Fields dirty) {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      myanimelist::Service::instance()->addListEntry(id, dirty);
      break;
    case ServiceId::Kitsu:
      kitsu::Service::instance()->addListEntry(id, dirty);
      break;
    case ServiceId::AniList:
      anilist::Service::instance()->addListEntry(id, dirty);
      break;
    case ServiceId::Unknown:
      break;
  }
}

void updateListEntry(const int id, const anime::list::Fields dirty) {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      myanimelist::Service::instance()->updateListEntry(id, dirty);
      break;
    case ServiceId::Kitsu:
      kitsu::Service::instance()->updateListEntry(id, dirty);
      break;
    case ServiceId::AniList:
      anilist::Service::instance()->updateListEntry(id, dirty);
      break;
    case ServiceId::Unknown:
      break;
  }
}

void deleteListEntry(const int id) {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      myanimelist::Service::instance()->deleteListEntry(id);
      break;
    case ServiceId::Kitsu:
      kitsu::Service::instance()->deleteListEntry(id);
      break;
    case ServiceId::AniList:
      anilist::Service::instance()->deleteListEntry(id);
      break;
    case ServiceId::Unknown:
      break;
  }
}

bool isUserAuthenticated() {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      return taiga::accounts()->myanimelistAuthenticated();
    case ServiceId::Kitsu:
      return taiga::accounts()->kitsuAuthenticated();
    case ServiceId::AniList:
      return taiga::accounts()->anilistAuthenticated();
    case ServiceId::Unknown:
      break;
  }
  return false;
}

bool willAuthenticate() {
  if (isUserAuthenticated()) return false;

  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      return !taiga::accounts()->myanimelistAccessToken().empty();
    case ServiceId::Kitsu:
      return !taiga::accounts()->kitsuPassword().empty();
    case ServiceId::AniList:
      return !taiga::accounts()->anilistToken().empty();
    case ServiceId::Unknown:
      break;
  }
  return false;
}

////////////////////////////////////////////////////////////////////////////////

QString animePageUrl(const int id) {
  switch (currentServiceId()) {
    case ServiceId::MyAnimeList:
      return QString::fromStdString(myanimelist::animePageUrl(id));
    case ServiceId::Kitsu:
      return QString::fromStdString(kitsu::animePageUrl(id));
    case ServiceId::AniList:
      return QString::fromStdString(anilist::animePageUrl(id));
    case ServiceId::Unknown:
      break;
  }
  return {};
}

void invalidateAnime(const int id) {
  if (queue()->hasItem(id)) return;

  anime::db()->deleteEntry(id);
  anime::db()->deleteItem(id);
}

void pruneMissingEntries(const QSet<int>& fetchedIds) {
  QList<int> staleIds;

  for (const auto& [animeId, entry] : anime::db()->entries().asKeyValueRange()) {
    if (fetchedIds.contains(animeId)) continue;
    if (queue()->hasItem(animeId)) continue;
    staleIds.append(animeId);
  }

  for (const auto animeId : staleIds) {
    anime::db()->deleteEntry(animeId);
  }
}

}  // namespace sync
