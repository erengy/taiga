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

#include "track/recognition_index.hpp"

#include <QTest>
#include <ranges>
#include <vector>

using track::recognition::TitleIndex;

namespace {

std::vector<int> findIds(const TitleIndex& index, const std::string& title) {
  return index.find(title) | std::views::transform(&TitleIndex::Match::id) |
         std::ranges::to<std::vector>();
}

}  // namespace

class RecognitionIndexTest : public QObject {
  Q_OBJECT

private slots:
  void findSortsByWeight() {
    TitleIndex index;
    index.add(1, "title", 0.5f);
    index.add(2, "title", 2.0f);
    index.add(3, "title", 0.5f);
    index.add(4, "title", 1.0f);

    QCOMPARE(findIds(index, "title"), (std::vector<int>{2, 4, 1, 3}));
    QVERIFY(index.find("other").empty());
  }

  void addKeepsHighestWeight() {
    TitleIndex index;
    index.add(1, "title", 0.5f);
    index.add(1, "title", 2.0f);
    index.add(1, "title", 1.0f);

    const auto matches = index.find("title");
    QCOMPARE(matches.size(), 1);
    QCOMPARE(matches[0].weight, 2.0f);
  }

  void remove() {
    TitleIndex index;
    index.add(1, "title", 1.0f);
    index.add(1, "synonym", 0.5f);
    index.add(2, "title", 1.0f);

    index.remove(1);
    index.remove(3);

    QCOMPARE(findIds(index, "title"), std::vector<int>{2});
    QVERIFY(index.find("synonym").empty());

    index.remove(2);
    QVERIFY(index.empty());
  }

  void removedIdCanBeAddedAgain() {
    TitleIndex index;
    index.add(1, "title", 1.0f);
    index.remove(1);
    index.add(1, "title", 1.0f);
    index.remove(1);

    QVERIFY(index.empty());
  }

  void clear() {
    TitleIndex index;
    QVERIFY(index.empty());
    index.add(1, "title", 1.0f);
    QVERIFY(!index.empty());
    index.clear();
    QVERIFY(index.empty());
    QVERIFY(index.find("title").empty());
  }
};

QTEST_APPLESS_MAIN(RecognitionIndexTest)
#include "recognition_index_test.moc"
