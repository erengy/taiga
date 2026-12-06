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

#include "base/settings.hpp"

#include <QJsonArray>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace {

class TestSettings final : public base::Settings {
public:
  explicit TestSettings(QString fileName) : fileName_{std::move(fileName)} {}

  using base::Settings::setValue;
  using base::Settings::value;

  int changeCount() const {
    return changeCount_;
  }

private:
  QString fileName() const override {
    return fileName_;
  }

  void onValueChanged(QAnyStringView) const override {
    ++changeCount_;
  }

  QString fileName_;
  mutable int changeCount_ = 0;
};

}  // namespace

class SettingsTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dir_.isValid());
  }

  void init() {
    QFile::remove(fileName());
  }

  void missingValueUsesDefault() {
    const TestSettings settings{fileName()};
    QVERIFY(!settings.value("key").isValid());
    QCOMPARE(settings.value("key", 5), 5);
  }

  void setValueIsReadBack() {
    const TestSettings settings{fileName()};
    QVERIFY(!settings.value("key").isValid());
    settings.setValue("key", 5);
    QCOMPARE(settings.value("key"), 5);
    settings.setValue("key", std::string_view{"text"});
    QCOMPARE(settings.value("key"), u"text"_s);
  }

  void valuesArePersisted() {
    TestSettings{fileName()}.setValue("group/key", true);
    QCOMPARE(TestSettings{fileName()}.value("group/key"), true);
  }

  void changesAreReportedOnce() {
    const TestSettings settings{fileName()};
    settings.setValue("key", 5);
    settings.setValue("key", 5);
    QCOMPARE(settings.changeCount(), 1);
    settings.setValue("key", 6);
    QCOMPARE(settings.changeCount(), 2);
  }

  void valuesAreComparedAsStored() {
    const TestSettings settings{fileName()};
    settings.setValue("list", QJsonArray{"a", "b"});
    settings.setValue("list", QVariantList{"a", "b"});
    QCOMPARE(settings.changeCount(), 1);
  }

private:
  QString fileName() const {
    return dir_.filePath(u"settings.json"_s);
  }

  QTemporaryDir dir_;
};

QTEST_APPLESS_MAIN(SettingsTest)
#include "settings_test.moc"
