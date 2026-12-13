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

#include "gui/utils/image_provider.hpp"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "sync/settings.hpp"
#include "taiga/network.hpp"
#include "utils/data_folder.hpp"
#include "utils/fake_network.hpp"

using namespace Qt::Literals::StringLiterals;
using gui::imageProvider;

namespace {

QByteArray pngData() {
  QImage image{2, 3, QImage::Format_RGB32};
  image.fill(Qt::red);
  QByteArray data;
  QBuffer buffer{&data};
  buffer.open(QIODevice::WriteOnly);
  image.save(&buffer, "PNG");
  return data;
}

}  // namespace

class ImageProviderTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    taiga::setNetwork(&network_);
    anime::db()->init();
    sync::settings::setService("anilist");
    imageProvider()->init();
  }

  void init() {
    network_.reset();
  }

  void downloadsMissingPoster() {
    addAnime(1);
    network_.respond(200, pngData());

    QVERIFY(!hasPoster(1));
    QTRY_VERIFY(hasPoster(1));

    const auto& requests = network_.requests();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests[0].url, QUrl{u"https://example.com/1.png"_s});
    QVERIFY(QFile::exists(posterPath(1)));
  }

  void loadsSavedPoster() {
    addAnime(2);
    writePoster(2);
    const QSignalSpy spy{imageProvider(), &gui::ImageProvider::posterChanged};

    QVERIFY(!hasPoster(2));
    QTRY_VERIFY(hasPoster(2));

    QCOMPARE(spy.count(), 1);
    QVERIFY(network_.requests().isEmpty());
  }

  void missingPosterClearsUrl() {
    addAnime(3);
    network_.respond(404, {});

    imageProvider()->loadPoster(3);

    QTRY_VERIFY(anime::db()->item(3)->imageUrl.empty());
    QCOMPARE(network_.requests().size(), 1);
  }

  void invalidImageIsNotSaved() {
    addAnime(4);
    for (int i = 0; i < 3; ++i) network_.respond(200, "<html>");

    imageProvider()->loadPoster(4);
    QTRY_COMPARE(network_.requests().size(), 1);
    waitForReplies();

    // Not downloaded again and again
    QTest::qWait(100);
    QCOMPARE(network_.requests().size(), 1);
    QVERIFY(!QFile::exists(posterPath(4)));
  }

  void stalePosterIsRevalidated() {
    addAnime(5, anime::Status::Airing);
    writePoster(5, QDateTime::currentDateTime().addDays(-8));
    network_.respond(304, {});

    QTRY_VERIFY(hasPoster(5));
    QTRY_COMPARE(network_.requests().size(), 1);
    waitForReplies();

    QVERIFY(network_.requests().at(0).request.hasRawHeader("If-Modified-Since"));
    // Not stale anymore
    QCOMPARE(QFileInfo{posterPath(5)}.lastModified().daysTo(QDateTime::currentDateTime()), 0);
  }

  void finishedAnimeIsNotRevalidated() {
    addAnime(6, anime::Status::FinishedAiring);
    writePoster(6, QDateTime::currentDateTime().addDays(-30));

    QTRY_VERIFY(hasPoster(6));
    QVERIFY(network_.requests().isEmpty());
  }

private:
  static void addAnime(const int id, const anime::Status status = anime::Status::Unknown) {
    anime::db()->updateItem(Anime{
        .id = id,
        .status = status,
        .imageUrl = u"https://example.com/%1.png"_s.arg(id).toStdString(),
    });
  }

  QString posterPath(const int id) const {
    return u"%1/cache/anilist/media/%2.png"_s.arg(dataFolder_.path()).arg(id);
  }

  void writePoster(const int id, const QDateTime& modified = QDateTime::currentDateTime()) const {
    QDir{}.mkpath(QFileInfo{posterPath(id)}.path());
    QFile file{posterPath(id)};
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(pngData());
    file.flush();
    QVERIFY(file.setFileTime(modified, QFileDevice::FileModificationTime));
  }

  static bool hasPoster(const int id) {
    return !imageProvider()->loadPoster(id).isNull();
  }

  void waitForReplies() const {
    QVERIFY(QTest::qWaitFor([this] { return !network_.hasPendingReplies(); }));
  }

  test::DataFolder dataFolder_;
  test::FakeNetwork network_;
};

QTEST_MAIN(ImageProviderTest)
#include "image_provider_test.moc"
