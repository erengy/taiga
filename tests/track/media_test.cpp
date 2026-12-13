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

#include "track/media.hpp"

#include <QTest>
#include <array>

#include "track/episode.hpp"

using anisthesia::MediaInfoType;
using track::media::PlayerWindow;

namespace {

PlayerWindow makeWindow(void* handle, std::vector<anisthesia::MediaInfo> information) {
  PlayerWindow window{.handle = handle};
  window.player.name = "Player";
  window.media.information = std::move(information);
  return window;
}

}  // namespace

class MediaTest : public QObject {
  Q_OBJECT

private slots:
  void videoFile() {
    const auto detected = track::media::detectMedia(
        {makeWindow(handle(0), {{MediaInfoType::File, "C:/Anime/[Group] Title - 03.mkv"}})},
        nullptr);
    if (!detected) QFAIL("Nothing detected");

    QCOMPARE(detected->window.handle, handle(0));
    QCOMPARE(detected->window.player.name, "Player");
    QCOMPARE(detected->file, "C:/Anime/[Group] Title - 03.mkv");
    QCOMPARE(detected->episode.element(anitomy::ElementKind::Title), "Title");
    QCOMPARE(detected->episode.element(anitomy::ElementKind::Episode), "03");
  }

  void firstVideoFile() {
    const auto detected =
        track::media::detectMedia({makeWindow(handle(0),
                                              {
                                                  {MediaInfoType::File, "C:/Anime/Title - 03.ass"},
                                                  {MediaInfoType::File, "C:/Anime/Title - 03.mkv"},
                                                  {MediaInfoType::File, "C:/Anime/Title - 04.mkv"},
                                              })},
                                  nullptr);
    if (!detected) QFAIL("Nothing detected");

    QCOMPARE(detected->file, "C:/Anime/Title - 03.mkv");
  }

  void filesWithoutVideoAreSkipped() {
    // The title would describe the same file
    const auto detected = track::media::detectMedia(
        {
            makeWindow(handle(0),
                       {
                           {MediaInfoType::File, "C:/Music/Title - 01.mp3"},
                           {MediaInfoType::Title, "Title - 01"},
                       }),
            makeWindow(handle(1), {{MediaInfoType::Title, "Other - 02"}}),
        },
        nullptr);
    if (!detected) QFAIL("Nothing detected");

    QCOMPARE(detected->window.handle, handle(1));
    QCOMPARE(detected->episode.element(anitomy::ElementKind::Title), "Other");
  }

  void title() {
    const auto detected =
        track::media::detectMedia({makeWindow(handle(0),
                                              {
                                                  {MediaInfoType::Title, "First - 01"},
                                                  {MediaInfoType::Title, "Second - 02"},
                                              })},
                                  nullptr);
    if (!detected) QFAIL("Nothing detected");

    QVERIFY(!detected->file);
    QCOMPARE(detected->episode.element(anitomy::ElementKind::Title), "First");
  }

  void windowTitleOverPageTitle() {
    const auto detected =
        track::media::detectMedia({makeWindow(handle(0),
                                              {
                                                  {MediaInfoType::Title, "Page - 01"},
                                                  {MediaInfoType::Unknown, "Window - 02"},
                                                  {MediaInfoType::Tab, "Tab - 03"},
                                              })},
                                  nullptr);
    if (!detected) QFAIL("Nothing detected");

    QCOMPARE(detected->episode.element(anitomy::ElementKind::Title), "Window");
  }

  void windowsInOrder() {
    const auto detected = track::media::detectMedia(
        {
            makeWindow(handle(0), {}),
            makeWindow(handle(1), {{MediaInfoType::Title, "First - 01"}}),
            makeWindow(handle(2), {{MediaInfoType::Title, "Second - 01"}}),
        },
        nullptr);
    if (!detected) QFAIL("Nothing detected");

    QCOMPARE(detected->window.handle, handle(1));
  }

  void previousWindowFirst() {
    const auto detected = track::media::detectMedia(
        {
            makeWindow(handle(0), {{MediaInfoType::Title, "First - 01"}}),
            makeWindow(handle(1), {{MediaInfoType::Title, "Second - 01"}}),
        },
        handle(1));
    if (!detected) QFAIL("Nothing detected");

    QCOMPARE(detected->window.handle, handle(1));
    QCOMPARE(detected->episode.element(anitomy::ElementKind::Title), "Second");
  }

  void previousWindowWithoutEpisode() {
    const auto detected = track::media::detectMedia(
        {
            makeWindow(handle(0), {{MediaInfoType::Title, "First - 01"}}),
            makeWindow(handle(1), {}),
        },
        handle(1));
    if (!detected) QFAIL("Nothing detected");

    QCOMPARE(detected->window.handle, handle(0));
  }

  void nothingPlaying() {
    QVERIFY(!track::media::detectMedia({}, nullptr));
    QVERIFY(!track::media::detectMedia({makeWindow(handle(0), {})}, nullptr));
  }

private:
  // Stand-in for a window handle
  void* handle(const std::size_t index) {
    return &handles_.at(index);
  }

  std::array<int, 3> handles_{};
};

QTEST_APPLESS_MAIN(MediaTest)
#include "media_test.moc"
