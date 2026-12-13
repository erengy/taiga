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

#include "share/discord.hpp"

#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "share/discord_rpc.hpp"
#include "sync/settings.hpp"
#include "track/episode.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using share::discord::ActivityType;
using share::discord::StatusDisplayType;

namespace {

track::Episode makeEpisode(const int animeId, const std::vector<std::string>& numbers) {
  track::Episode episode;
  for (const auto& number : numbers) {
    episode.addElement(anitomy::ElementKind::Episode, number);
  }
  episode.setAnimeId(animeId);
  return episode;
}

}  // namespace

class DiscordTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    sync::settings::setService("anilist");
    anime::db()->init();
    anime::db()->updateItems({
        Anime{
            .id = 1,
            .episodeCount = 12,
            .imageUrl = "https://example.com/1.jpg",
            .titles = {.romaji = "Title"},
        },
        Anime{.id = 2, .imageUrl = "http://example.com/2.jpg", .titles = {.romaji = "Other"}},
        Anime{.id = 3, .titles = {.romaji = "Private"}},
    });
    anime::db()->updateEntry(ListEntry{.animeId = 3, .isPrivate = true});
  }

  void buildActivity() {
    const auto activity = share::discord::buildActivity(makeEpisode(1, {"3"}), 1700000000);
    if (!activity) QFAIL("No activity");

    QCOMPARE(activity->type, ActivityType::Watching);
    QCOMPARE(activity->statusDisplayType, StatusDisplayType::Details);
    QCOMPARE(activity->details, u"Title"_s);
    QCOMPARE(activity->detailsUrl, u"https://anilist.co/anime/1"_s);
    QCOMPARE(activity->state, u"Episode 3/12"_s);
    QCOMPARE(activity->startTime, 1700000000);
    QCOMPARE(activity->largeImage, u"https://example.com/1.jpg"_s);
    QCOMPARE(activity->largeText, u"Title"_s);
    QCOMPARE(activity->largeUrl, u"https://anilist.co/anime/1"_s);
    QCOMPARE(activity->smallImage, u"anilist"_s);
    QCOMPARE(activity->smallText, u"AniList"_s);
    QCOMPARE(activity->buttons.size(), 1);
    QCOMPARE(activity->buttons[0].url, u"https://anilist.co/anime/1"_s);
  }

  void episodeState_data() {
    QTest::addColumn<int>("animeId");
    QTest::addColumn<std::vector<std::string>>("numbers");
    QTest::addColumn<QString>("state");

    QTest::newRow("range") << 1 << std::vector<std::string>{"3", "4"} << u"Episode 3-4/12"_s;
    QTest::newRow("unknown count") << 2 << std::vector<std::string>{"3"} << u"Episode 3"_s;
    QTest::newRow("no number") << 1 << std::vector<std::string>{} << QString{};
  }

  void episodeState() {
    QFETCH(const int, animeId);
    QFETCH(const std::vector<std::string>, numbers);
    QFETCH(const QString, state);

    const auto activity = share::discord::buildActivity(makeEpisode(animeId, numbers), 0);
    if (!activity) QFAIL("No activity");
    QCOMPARE(activity->state, state);
  }

  void insecureImageUsesDefault() {
    const auto activity = share::discord::buildActivity(makeEpisode(2, {"1"}), 0);
    if (!activity) QFAIL("No activity");
    QCOMPARE(activity->largeImage, u"default"_s);
  }

  void unshareableAnime() {
    QVERIFY(!share::discord::buildActivity(makeEpisode(3, {"1"}), 0));
    QVERIFY(!share::discord::buildActivity(makeEpisode(anime::kUnknownId, {"1"}), 0));
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(DiscordTest)
#include "discord_test.moc"
