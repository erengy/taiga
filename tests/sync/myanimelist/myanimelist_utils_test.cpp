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

#include "sync/myanimelist/myanimelist_utils.hpp"

#include <QJsonObject>
#include <QTest>
#include <QUrl>
#include <QUrlQuery>

#include "media/anime_list.hpp"
#include "media/anime_season.hpp"
#include "sync/myanimelist/myanimelist_parsers.hpp"

using namespace Qt::Literals::StringLiterals;

class MyAnimeListUtilsTest : public QObject {
  Q_OBJECT

private slots:
  void listScoreRoundTrip() {
    for (int score = 0; score <= 10; ++score) {
      QCOMPARE(sync::myanimelist::fromListScore(sync::myanimelist::parseListScore(score)), score);
    }
  }

  void listStatusRoundTrip() {
    using anime::list::Status;
    for (const auto status : {Status::Watching, Status::Completed, Status::OnHold, Status::Dropped,
                              Status::PlanToWatch}) {
      QCOMPARE(sync::myanimelist::parseListStatus(sync::myanimelist::fromListStatus(status)),
               status);
    }
  }

  void fromSeasonName() {
    QCOMPARE(sync::myanimelist::fromSeasonName(anime::SeasonName::Summer), u"summer"_s);
    QVERIFY(sync::myanimelist::fromSeasonName(anime::SeasonName::Unknown).isEmpty());
  }

  void pagingOffset() {
    const QJsonObject paging{
        {"next", "https://api.myanimelist.net/v2/users/@me/animelist?offset=1000&limit=1000"},
        {"previous", "https://api.myanimelist.net/v2/users/@me/animelist?limit=1000"},
    };
    QCOMPARE(sync::myanimelist::pagingOffset(paging, u"next"_s), 1000);
    QCOMPARE(sync::myanimelist::pagingOffset(paging, u"previous"_s), std::nullopt);
    QCOMPARE(sync::myanimelist::pagingOffset(QJsonObject{}, u"next"_s), std::nullopt);
  }

  void authorizationCodeUrl() {
    std::string codeVerifier;
    const QUrl url{QString::fromStdString(sync::myanimelist::authorizationCodeUrl(codeVerifier))};

    QCOMPARE(codeVerifier.size(), 64);
    const QUrlQuery query{url};
    QCOMPARE(query.queryItemValue(u"code_challenge"_s), QString::fromStdString(codeVerifier));
    QCOMPARE(query.queryItemValue(u"code_challenge_method"_s), u"plain"_s);
    QCOMPARE(query.queryItemValue(u"response_type"_s), u"code"_s);
  }

  void animePageUrl() {
    QCOMPARE(sync::myanimelist::animePageUrl(5114), "https://myanimelist.net/anime/5114/");
  }
};

QTEST_APPLESS_MAIN(MyAnimeListUtilsTest)
#include "myanimelist_utils_test.moc"
