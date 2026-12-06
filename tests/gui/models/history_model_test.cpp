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

#include "gui/models/history_model.hpp"

#include <QAbstractItemModelTester>
#include <QDateTime>
#include <QSignalSpy>
#include <QTest>
#include <memory>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using gui::HistoryModel;

class HistoryModelTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
    anime::history()->init();
    anime::db()->updateItem(Anime{.id = 1, .titles = {.romaji = "Romaji", .english = "English"}});
  }

  void init() {
    anime::history()->clear();
    anime::settings::setTitleLanguage(anime::TitleLanguage::Romaji);
    model_ = std::make_unique<HistoryModel>(nullptr);
    tester_ = std::make_unique<QAbstractItemModelTester>(model_.get());
  }

  void cleanup() {
    tester_.reset();
    model_.reset();
  }

  void rowsFollowHistory() {
    QCOMPARE(model_->rowCount(), 0);

    anime::history()->add(1, 3, QDateTime::currentSecsSinceEpoch());
    anime::history()->add(2, 1, QDateTime::currentSecsSinceEpoch());
    QCOMPARE(model_->rowCount(), 2);

    anime::history()->remove(anime::history()->items().front().id);
    QCOMPARE(model_->rowCount(), 1);
  }

  void display() {
    anime::history()->add(1, 3, QDateTime::currentSecsSinceEpoch() - 30);
    anime::history()->add(2, 1, 0);

    QCOMPARE(model_->index(0, HistoryModel::ColumnTitle).data(), u"Romaji"_s);
    QCOMPARE(model_->index(0, HistoryModel::ColumnDetails).data(), u"Episode: 3"_s);
    QCOMPARE(model_->index(0, HistoryModel::ColumnModified).data(), u"a moment ago"_s);

    // Unknown anime and time
    QVERIFY(!model_->index(1, HistoryModel::ColumnTitle).data().isValid());
    QCOMPARE(model_->index(1, HistoryModel::ColumnModified).data(), u"-"_s);
  }

  void titleLanguageChangeUpdatesTitles() {
    anime::history()->add(1, 3, QDateTime::currentSecsSinceEpoch());
    const QSignalSpy spy{model_.get(), &HistoryModel::dataChanged};

    anime::settings::setTitleLanguage(anime::TitleLanguage::English);

    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(model_->index(0, HistoryModel::ColumnTitle).data(), u"English"_s);
  }

private:
  test::DataFolder dataFolder_;
  std::unique_ptr<HistoryModel> model_;
  std::unique_ptr<QAbstractItemModelTester> tester_;
};

QTEST_MAIN(HistoryModelTest)
#include "history_model_test.moc"
