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

#include "taiga/settings_store.hpp"

#include <QCoreApplication>
#include <QObject>
#include <QSignalSpy>
#include <QTest>
#include <memory>

#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;

class SettingsStoreTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
  }

  // Delivers changes that a test made without waiting for them, so the next test doesn't get them
  void cleanup() {
    QCoreApplication::processEvents();
  }

  void stringListRoundTrips() {
    const std::vector<std::string> list{"Action", "日常"};
    taiga::settingsStore()->setStringList("list", list);
    QCOMPARE(taiga::settingsStore()->stringList("list"), list);
  }

  void missingStringListIsEmpty() {
    QVERIFY(taiga::settingsStore()->stringList("missing").empty());
  }

  void changesAreEmittedTogether() {
    QSignalSpy spy{taiga::settingsStore(), &taiga::SettingsStore::changed};
    taiga::settingsStore()->setValue("a", 1);
    taiga::settingsStore()->setValue("b", 1);
    QCOMPARE(spy.count(), 0);

    QVERIFY(spy.wait());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().value<QSet<QString>>(), (QSet<QString>{u"a"_s, u"b"_s}));
  }

  void unchangedValueIsNotEmitted() {
    taiga::settingsStore()->setValue("c", 1);
    QSignalSpy spy{taiga::settingsStore(), &taiga::SettingsStore::changed};
    QVERIFY(spy.wait());

    taiga::settingsStore()->setValue("c", 1);
    QVERIFY(!spy.wait(100));
    QCOMPARE(spy.count(), 1);
  }

  void observerIsCalledOncePerBatch() {
    const QObject context;
    int calls = 0;
    taiga::settingsStore()->observe(&context, {"d"_L1, "e"_L1}, [&calls] { ++calls; });

    taiga::settingsStore()->setValue("d", 1);
    taiga::settingsStore()->setValue("e", 1);
    QTRY_COMPARE(calls, 1);

    taiga::settingsStore()->setValue("f", 1);
    QSignalSpy spy{taiga::settingsStore(), &taiga::SettingsStore::changed};
    QVERIFY(spy.wait());
    QCOMPARE(calls, 1);
  }

  void observerStopsWithContext() {
    int calls = 0;
    auto context = std::make_unique<QObject>();
    taiga::settingsStore()->observe(context.get(), {"g"_L1}, [&calls] { ++calls; });
    context.reset();

    taiga::settingsStore()->setValue("g", 1);
    QSignalSpy spy{taiga::settingsStore(), &taiga::SettingsStore::changed};
    QVERIFY(spy.wait());
    QCOMPARE(calls, 0);
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(SettingsStoreTest)
#include "settings_store_test.moc"
