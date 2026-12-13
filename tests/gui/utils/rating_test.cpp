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

#include "gui/utils/rating.hpp"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QTest>

#include "sync/settings.hpp"
#include "taiga/accounts.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;

class RatingTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
  }

  void formatFollowsService() {
    sync::settings::setService("myanimelist");
    QCOMPARE(gui::formatRating(85), u"(8) Very Good"_s);
    QCOMPARE(gui::formatRating(0), u"-"_s);

    sync::settings::setService("kitsu");
    taiga::accounts()->setKitsuRatingSystem("advanced");
    QCOMPARE(gui::formatRating(85), u"8.5"_s);

    sync::settings::setService("anilist");
    taiga::accounts()->setAnilistRatingSystem("POINT_100");
    QCOMPARE(gui::formatRating(85), u"85"_s);
    QCOMPARE(gui::formatRating(0, u"?"_s), u"?"_s);

    sync::settings::setService("unknown");
    QCOMPARE(gui::formatRating(85), u"85"_s);
  }

  void comboBoxPicksNearestValue() {
    sync::settings::setService("myanimelist");
    QComboBox comboBox;
    gui::populateRatingComboBox(&comboBox);
    QCOMPARE(comboBox.count(), 11);

    gui::setRatingComboBoxValue(&comboBox, 70);
    QCOMPARE(comboBox.currentData().toInt(), 70);
    gui::setRatingComboBoxValue(&comboBox, 73);
    QCOMPARE(comboBox.currentData().toInt(), 70);
    gui::setRatingComboBoxValue(&comboBox, 0);
    QCOMPARE(comboBox.currentData().toInt(), 0);
  }

  void spinBox_data() {
    QTest::addColumn<QString>("ratingSystem");
    QTest::addColumn<bool>("usesSpinBox");
    QTest::addColumn<double>("value");

    QTest::newRow("100 point") << u"POINT_100"_s << true << 73.0;
    QTest::newRow("10 point decimal") << u"POINT_10_DECIMAL"_s << true << 7.3;
    QTest::newRow("10 point") << u"POINT_10"_s << false << 73.0;
  }

  void spinBox() {
    QFETCH(const QString, ratingSystem);
    QFETCH(const bool, usesSpinBox);
    QFETCH(const double, value);

    sync::settings::setService("anilist");
    taiga::accounts()->setAnilistRatingSystem(ratingSystem.toStdString());
    QCOMPARE(gui::usesRatingSpinBox(), usesSpinBox);
    if (!usesSpinBox) return;

    QDoubleSpinBox spinBox;
    gui::populateRatingSpinBox(&spinBox);
    gui::setRatingSpinBoxValue(&spinBox, 73);
    QCOMPARE(spinBox.value(), value);
    QCOMPARE(gui::ratingSpinBoxValue(&spinBox), 73);
  }

  void spinBoxOnlyForAniList() {
    sync::settings::setService("kitsu");
    QVERIFY(!gui::usesRatingSpinBox());
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_MAIN(RatingTest)
#include "rating_test.moc"
