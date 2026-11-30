#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <optional>

import dynamic_set;
import set_implementation;
import vector_implementation;
import avl_implementation;
import segment_tree_implementation;
import treap_implementation;
import sqrt_implementation;

template <typename T> class DynamicSetTest : public ::testing::Test
{
  protected:
    T set;
};

using Implementations =
    ::testing::Types<SetImplementation, VectorImplementation, AVLImplementation, SegmentTreeImplementation,
                     TreapImplementation, SqrtDecompositionImplementation>;
TYPED_TEST_SUITE(DynamicSetTest, Implementations);

// --- Test data set ---
// Unsorted, with duplicates, negatives and zero.
constexpr std::array<int, 24> kData = {
    5, -3, 8, 0, 5, 12, -7, 3, 8, -3, 1, 0, 42, -15, 21, 21, -42, 100, -100, 17, -8, 60, -1, 33,
};

// The same data without duplicates, in ascending order (19 elements).
// Index in this array + 1 = the k for kth().
constexpr std::array<int, 19> kSorted = {-100, -42, -15, -8, -7, -3, -1, 0, 1, 3, 5, 8, 12, 17, 21, 33, 42, 60, 100};

template <typename Set> void fill(Set &s)
{
    for (int x : kData)
    {
        s.insert(x);
    }
}

// --- Empty set ---

TYPED_TEST(DynamicSetTest, EmptySet)
{
    EXPECT_EQ(this->set.kth(1), std::nullopt);
    EXPECT_EQ(this->set.count_less(0), 0);
    EXPECT_EQ(this->set.count_in_range(-1000, 1000), 0);
    EXPECT_EQ(this->set.count_in_range(0, 0), 0);
}

// --- Small hand-written cases ---

TYPED_TEST(DynamicSetTest, InsertIgnoresDuplicates)
{
    this->set.insert(5);
    this->set.insert(5);
    this->set.insert(3);

    EXPECT_EQ(this->set.count_less(100), 2);
    EXPECT_EQ(this->set.kth(1), 3);
    EXPECT_EQ(this->set.kth(2), 5);
    EXPECT_EQ(this->set.kth(3), std::nullopt);
}

TYPED_TEST(DynamicSetTest, ExtremeValues)
{
    constexpr int lo = std::numeric_limits<int>::min();
    constexpr int hi = std::numeric_limits<int>::max();
    this->set.insert(hi);
    this->set.insert(lo);
    this->set.insert(0);

    EXPECT_EQ(this->set.kth(1), lo);
    EXPECT_EQ(this->set.kth(2), 0);
    EXPECT_EQ(this->set.kth(3), hi);
    EXPECT_EQ(this->set.count_less(hi), 2);
    EXPECT_EQ(this->set.count_in_range(lo, hi), 2); // 0 and hi
}

// --- Test data set ---

TYPED_TEST(DynamicSetTest, KthOnDataSet)
{
    fill(this->set);

    for (int k = 1; k <= static_cast<int>(kSorted.size()); ++k)
    {
        EXPECT_EQ(this->set.kth(k), kSorted[k - 1]) << "kth(" << k << ")";
    }

    // Out of bounds
    EXPECT_EQ(this->set.kth(0), std::nullopt);
    EXPECT_EQ(this->set.kth(-1), std::nullopt);
    EXPECT_EQ(this->set.kth(20), std::nullopt);
}

TYPED_TEST(DynamicSetTest, CountLessOnDataSet)
{
    fill(this->set);

    // Set: -100 -42 -15 -8 -7 -3 -1 0 1 3 5 8 12 17 21 33 42 60 100
    EXPECT_EQ(this->set.count_less(-1000), 0);
    EXPECT_EQ(this->set.count_less(-100), 0); // strictly less
    EXPECT_EQ(this->set.count_less(-99), 1);
    EXPECT_EQ(this->set.count_less(-7), 4);   // -100, -42, -15, -8
    EXPECT_EQ(this->set.count_less(0), 7);    // all negatives
    EXPECT_EQ(this->set.count_less(1), 8);    // negatives + 0
    EXPECT_EQ(this->set.count_less(6), 11);   // up to and including 5
    EXPECT_EQ(this->set.count_less(42), 16);  // up to and including 33
    EXPECT_EQ(this->set.count_less(100), 18); // 100 itself excluded
    EXPECT_EQ(this->set.count_less(101), 19);
}

TYPED_TEST(DynamicSetTest, CountInRangeOnDataSet)
{
    fill(this->set);

    // Set: -100 -42 -15 -8 -7 -3 -1 0 1 3 5 8 12 17 21 33 42 60 100
    // Range is (l, r]: left bound excluded, right bound included.
    EXPECT_EQ(this->set.count_in_range(-1000, 1000), 19); // everything
    EXPECT_EQ(this->set.count_in_range(-100, 100), 18);   // all but -100
    EXPECT_EQ(this->set.count_in_range(-101, -100), 1);   // only -100
    EXPECT_EQ(this->set.count_in_range(-100, -100), 0);   // empty range
    EXPECT_EQ(this->set.count_in_range(-8, 3), 6);        // -7,-3,-1,0,1,3
    EXPECT_EQ(this->set.count_in_range(0, 12), 5);        // 1,3,5,8,12
    EXPECT_EQ(this->set.count_in_range(5, 8), 1);         // only 8
    EXPECT_EQ(this->set.count_in_range(21, 60), 3);       // 33,42,60
    EXPECT_EQ(this->set.count_in_range(100, 1000), 0);    // nothing above 100
    EXPECT_EQ(this->set.count_in_range(50, 20), 0);       // l > r
}