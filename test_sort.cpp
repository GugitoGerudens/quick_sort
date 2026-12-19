#include "sort.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Item {
    int key;
    std::string label;

    bool operator==(const Item& other) const {
        return key == other.key && label == other.label;
    }
};

struct MoveProbe {
    static int copies;
    static int moves;

    int value;

    MoveProbe() : value(0) {}

    explicit MoveProbe(int v) : value(v) {}

    MoveProbe(const MoveProbe& other) : value(other.value) { ++copies; }

    MoveProbe(MoveProbe&& other) noexcept : value(other.value) {
        other.value = -1;
        ++moves;
    }

    MoveProbe& operator=(const MoveProbe& other) {
        value = other.value;
        ++copies;
        return *this;
    }

    MoveProbe& operator=(MoveProbe&& other) noexcept {
        value = other.value;
        other.value = -1;
        ++moves;
        return *this;
    }
};

int MoveProbe::copies = 0;
int MoveProbe::moves = 0;

template <typename T, typename Compare>
void expect_matches_std_sort(std::vector<T> data, Compare comp) {
    std::vector<T> expected = data;
    std::sort(expected.begin(), expected.end(), comp);
    if (!data.empty()) {
        sort(data.data(), data.data() + data.size(), comp);
    } else {
        sort(data.data(), data.data(), comp);
    }
    EXPECT_EQ(data, expected);
}

}  // namespace

TEST(SortTest, EmptyRange) {
    int data[1] = {7};
    sort(data, data, [](int a, int b) { return a < b; });
    EXPECT_EQ(data[0], 7);

    std::vector<int> empty;
    sort(empty.data(), empty.data(), [](int a, int b) { return a < b; });
    EXPECT_TRUE(empty.empty());
}

TEST(SortTest, SingleElement) {
    int data[1] = {4};
    sort(data, data + 1, [](int a, int b) { return a < b; });
    EXPECT_EQ(data[0], 4);
}

TEST(SortTest, TwoElementsBothOrders) {
    int ascending[2] = {1, 2};
    sort(ascending, ascending + 2, [](int a, int b) { return a < b; });
    EXPECT_EQ(ascending[0], 1);
    EXPECT_EQ(ascending[1], 2);

    int descending[2] = {2, 1};
    sort(descending, descending + 2, [](int a, int b) { return a < b; });
    EXPECT_EQ(descending[0], 1);
    EXPECT_EQ(descending[1], 2);

    int equal[2] = {5, 5};
    sort(equal, equal + 2, [](int a, int b) { return a < b; });
    EXPECT_EQ(equal[0], 5);
    EXPECT_EQ(equal[1], 5);
}

TEST(SortTest, TaskExampleOnHundredInts) {
    int data[100];
    for (int i = 0; i < 100; ++i) {
        data[i] = 100 - i;
    }
    sort(data, data + 100, [](int a, int b) { return a < b; });
    for (int i = 0; i < 100; ++i) {
        EXPECT_EQ(data[i], i + 1);
    }
}

TEST(SortTest, AllPermutationsOfFiveInts) {
    int base[5] = {1, 2, 3, 4, 5};
    do {
        int data[5];
        std::copy(base, base + 5, data);
        sort(data, data + 5, [](int a, int b) { return a < b; });
        for (int i = 0; i < 5; ++i) {
            EXPECT_EQ(data[i], i + 1);
        }
    } while (std::next_permutation(base, base + 5));
}

TEST(SortTest, AlreadySorted) {
    std::vector<int> data(1000);
    std::iota(data.begin(), data.end(), 0);
    expect_matches_std_sort(data, [](int a, int b) { return a < b; });
}

TEST(SortTest, ReverseSorted) {
    std::vector<int> data(1000);
    std::iota(data.begin(), data.end(), 0);
    std::reverse(data.begin(), data.end());
    expect_matches_std_sort(data, [](int a, int b) { return a < b; });
}

TEST(SortTest, AllEqual) {
    expect_matches_std_sort(std::vector<int>(500, 7), [](int a, int b) { return a < b; });
}

TEST(SortTest, Duplicates) {
    expect_matches_std_sort(
        std::vector<int>{3, 1, 2, 3, 1, 2, 3, 0, 0, 1},
        [](int a, int b) { return a < b; });
}

TEST(SortTest, NegativesAndZero) {
    expect_matches_std_sort(
        std::vector<int>{-5, 0, -1, 8, -5, 3, 0, -100, 8},
        [](int a, int b) { return a < b; });
}

TEST(SortTest, DescendingComparator) {
    expect_matches_std_sort(
        std::vector<int>{1, 5, 2, 5, 0, -3, 9, 2},
        [](int a, int b) { return a > b; });
}

TEST(SortTest, Strings) {
    expect_matches_std_sort(
        std::vector<std::string>{"pear", "apple", "", "fig", "apple", "banana", "fig", "apricot"},
        [](const std::string& a, const std::string& b) { return a < b; });
}

TEST(SortTest, StringsSortedAndReversed) {
    std::vector<std::string> sorted = {"a", "b", "c", "d", "e", "f"};
    expect_matches_std_sort(sorted, [](const std::string& a, const std::string& b) { return a < b; });

    std::vector<std::string> reversed = {"f", "e", "d", "c", "b", "a"};
    expect_matches_std_sort(reversed, [](const std::string& a, const std::string& b) { return a < b; });
}

TEST(SortTest, StringsByLengthThenText) {
    auto comp = [](const std::string& a, const std::string& b) {
        if (a.size() != b.size()) {
            return a.size() < b.size();
        }
        return a < b;
    };
    expect_matches_std_sort(
        std::vector<std::string>{"ccc", "a", "bb", "dddd", "a", "cc", "", "b"},
        comp);
}

TEST(SortTest, ItemsByKeyThenLabel) {
    auto comp = [](const Item& a, const Item& b) {
        if (a.key != b.key) {
            return a.key < b.key;
        }
        return a.label < b.label;
    };
    expect_matches_std_sort(
        std::vector<Item>{
            {2, "b"},
            {1, "c"},
            {2, "a"},
            {1, "a"},
            {3, "a"},
            {2, "c"},
        },
        comp);
}

TEST(SortTest, ManyRandomIntArrays) {
    std::mt19937 rng(20261212);
    std::uniform_int_distribution<int> size_dist(0, 80);
    std::uniform_int_distribution<int> value_dist(-20, 20);
    for (int sample = 0; sample < 200; ++sample) {
        std::vector<int> data(size_dist(rng));
        for (int& value : data) {
            value = value_dist(rng);
        }
        expect_matches_std_sort(data, [](int a, int b) { return a < b; });
    }
}

TEST(SortTest, LargeRandomInts) {
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> value_dist(-1000000, 1000000);
    std::vector<int> data(100000);
    for (int& value : data) {
        value = value_dist(rng);
    }
    expect_matches_std_sort(data, [](int a, int b) { return a < b; });
}

TEST(SortTest, LargeReverseInts) {
    std::vector<int> data(20000);
    std::iota(data.begin(), data.end(), 1);
    std::reverse(data.begin(), data.end());
    expect_matches_std_sort(data, [](int a, int b) { return a < b; });
}

TEST(SortTest, LargeAllEqualInts) {
    expect_matches_std_sort(std::vector<int>(20000, 42), [](int a, int b) { return a < b; });
}

TEST(SortTest, LargeStrings) {
    std::vector<std::string> data;
    data.reserve(2000);
    for (int i = 0; i < 2000; ++i) {
        data.push_back("item-" + std::to_string(2000 - i) + "-bushel");
    }
    expect_matches_std_sort(data, [](const std::string& a, const std::string& b) { return a < b; });
}

TEST(SortTest, ExchangesUseMove) {
    MoveProbe data[24];
    for (int i = 0; i < 24; ++i) {
        data[i].value = 24 - i;
    }
    MoveProbe::copies = 0;
    MoveProbe::moves = 0;

    sort(data, data + 24, [](const MoveProbe& a, const MoveProbe& b) { return a.value < b.value; });

    for (int i = 0; i < 24; ++i) {
        EXPECT_EQ(data[i].value, i + 1);
    }
    EXPECT_GT(MoveProbe::moves, 0);
    EXPECT_GT(MoveProbe::copies, 0);
}
