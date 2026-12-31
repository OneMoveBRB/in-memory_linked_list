#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <imlist/imlist.h>
#include <imlist/debug.h>

namespace {

using ListPtr = std::unique_ptr<IMList, decltype(&IMListDtor)>;

static ListPtr MakeList(size_t capacity) {
    return ListPtr(IMListCtor(capacity, sizeof(int)), IMListDtor);
}

static void CheckList(IMList* list, const std::vector<int>& expected) {
    ASSERT_TRUE(IMListVerify(list));
    ASSERT_EQ(IMListSize(list), expected.size());
    ASSERT_GE(IMListCapacity(list), expected.size());
    ASSERT_EQ(IMListEmpty(list), expected.empty());

    IMListIter end = IMListEnd(list);
    IMListIter iter = IMListBegin(list);
    IMListIter prev = end;
    for (size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(IMListIterValid(list, iter));
        ASSERT_EQ(IMListPrev(list, iter), prev);
        ASSERT_EQ(IMListAt(list, i), iter);
        const void* value = IMListConstValue(list, iter);
        ASSERT_NE(value, nullptr);
        ASSERT_EQ(value, IMListValue(list, iter));
        ASSERT_EQ(*static_cast<const int*>(value), expected[i]);
        prev = iter;
        iter = IMListNext(list, iter);
    }

    ASSERT_EQ(iter, end);
    ASSERT_EQ(IMListBack(list), prev);
    ASSERT_EQ(IMListAt(list, expected.size()), end);
    ASSERT_EQ(IMListAt(list, SIZE_MAX), end);

    for (size_t i = expected.size(); i > 0; --i) {
        iter = IMListPrev(list, iter);
        ASSERT_EQ(iter, IMListAt(list, i - 1));
    }

    ASSERT_EQ(iter, IMListBegin(list));
}

TEST(Lifetime, InvalidSizesAndNullList) {
    EXPECT_EQ(IMListCtor(1, 0), nullptr);
    EXPECT_EQ(IMListCtor(SIZE_MAX, sizeof(int)), nullptr);
    EXPECT_EQ(IMListCtor(2, SIZE_MAX), nullptr);
    IMListDtor(nullptr);
    IMListClear(nullptr);
    EXPECT_FALSE(IMListVerify(nullptr));
    EXPECT_TRUE(IMListEmpty(nullptr));
    EXPECT_EQ(IMListCapacity(nullptr), 0u);
    EXPECT_EQ(IMListBegin(nullptr), IMListEnd(nullptr));
    EXPECT_EQ(IMListBack(nullptr), IMListEnd(nullptr));
    EXPECT_EQ(IMListPrev(nullptr, 0), 0u);
    EXPECT_EQ(IMListNext(nullptr, 1), 0u);
    EXPECT_EQ(IMListAt(nullptr, 0), 0u);
    EXPECT_FALSE(IMListIterValid(nullptr, 1));
    EXPECT_EQ(IMListValue(nullptr, 1), nullptr);
    EXPECT_EQ(IMListConstValue(nullptr, 1), nullptr);
    EXPECT_EQ(IMListReserve(nullptr, 5), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListShrinkToFit(nullptr), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListCompact(nullptr), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListLinearize(nullptr), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListPopFront(nullptr), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListPopBack(nullptr), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListErase(nullptr, 1, nullptr), IMLIST_INVALID_ARGUMENT);
    int value = 7;
    EXPECT_EQ(IMListPushBack(nullptr, &value), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListPushFront(nullptr, &value), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListInsertAfter(nullptr, 0, &value, nullptr), IMLIST_INVALID_ARGUMENT);
}

TEST(Lifetime, ZeroCapacityAndUnderflow) {
    auto list = MakeList(0);
    ASSERT_NE(list, nullptr);
    EXPECT_EQ(IMListCapacity(list.get()), 0u);
    EXPECT_EQ(IMListEnd(list.get()), 0u);
    EXPECT_EQ(IMListPopBack(list.get()), IMLIST_UNDERFLOW);
    EXPECT_EQ(IMListPopFront(list.get()), IMLIST_UNDERFLOW);
    EXPECT_EQ(IMListErase(list.get(), 0, nullptr), IMLIST_INVALID_ITERATOR);
    CheckList(list.get(), {});

    int value = 17;
    ASSERT_EQ(IMListPushFront(list.get(), &value), IMLIST_OK);
    CheckList(list.get(), {17});
    ASSERT_EQ(IMListPopBack(list.get()), IMLIST_OK);
    CheckList(list.get(), {});
}

TEST(Lifetime, ClearKeepsStorageReusable) {
    auto list = MakeList(4);
    for (int i = 0; i < 4; ++i) {
        ASSERT_EQ(IMListPushFront(list.get(), &i), IMLIST_OK);
    }

    ASSERT_EQ(IMListErase(list.get(), IMListAt(list.get(), 1), nullptr), IMLIST_OK);

    IMListClear(list.get());
    IMListClear(list.get());
    CheckList(list.get(), {});
    EXPECT_EQ(IMListCapacity(list.get()), 4u);

    for (int i = 0; i < 4; ++i) {
        ASSERT_EQ(IMListPushBack(list.get(), &i), IMLIST_OK);
    }

    EXPECT_EQ(IMListCapacity(list.get()), 4u);
    CheckList(list.get(), {0, 1, 2, 3});
}

TEST(Values, CopiesEntireStructAndAcceptsSourceInsideList) {
    struct Pair {
        int first;
        int second;
    };

    ListPtr list(IMListCtor(1, sizeof(Pair)), IMListDtor);
    Pair source = {11, 22};
    ASSERT_EQ(IMListPushBack(list.get(), &source), IMLIST_OK);
    source.second = 0;

    auto* first = static_cast<Pair*>(IMListValue(list.get(), IMListBegin(list.get())));
    ASSERT_NE(first, nullptr);
    ASSERT_EQ(first->second, 22);
    ASSERT_EQ(IMListPushBack(list.get(), first), IMLIST_OK);

    first = static_cast<Pair*>(IMListValue(list.get(), IMListBegin(list.get())));
    ASSERT_NE(first, nullptr);
    auto* last = static_cast<Pair*>(IMListValue(list.get(), IMListBack(list.get())));
    ASSERT_NE(last, nullptr);
    ASSERT_NE(last, first);

    first->first = 0;

    EXPECT_EQ(last->first, 11);
    EXPECT_EQ(last->second, 22);
    EXPECT_TRUE(IMListVerify(list.get()));
}

TEST(Values, ForEachUsesLogicalOrderAndContext) {
    auto list = MakeList(3);
    for (int i = 0; i < 3; ++i) {
        ASSERT_EQ(IMListPushFront(list.get(), &i), IMLIST_OK);
    }

    std::vector<int> seen;
    auto visit = [](void* value, void* context) {
        int* number = static_cast<int*>(value);
        static_cast<std::vector<int>*>(context)->push_back(*number);
        *number += 10;
    };

    IMListForEach(nullptr, visit, &seen);
    IMListForEach(list.get(), nullptr, nullptr);
    IMListForEach(list.get(), visit, &seen);
    CheckList(list.get(), {12, 11, 10});
    IMListClear(list.get());
    IMListForEach(list.get(), visit, &seen);
    EXPECT_EQ(seen, (std::vector<int>{2, 1, 0}));
}

TEST(Iterators, InsertBeforeAfterAndEraseReturnNeighbors) {
    auto list = MakeList(1);
    int a = 1, b = 2, c = 3;
    IMListIter first = 0, middle = 0, last = 0;
    ASSERT_EQ(IMListInsertBefore(list.get(), IMListEnd(list.get()), &a, &first), IMLIST_OK);
    ASSERT_EQ(IMListInsertAfter(list.get(), first, &c, &last), IMLIST_OK);
    ASSERT_EQ(IMListInsertBefore(list.get(), last, &b, &middle), IMLIST_OK);
    EXPECT_EQ(IMListBegin(list.get()), first);
    EXPECT_EQ(IMListNext(list.get(), first), middle);
    EXPECT_EQ(IMListPrev(list.get(), IMListEnd(list.get())), last);
    CheckList(list.get(), {1, 2, 3});

    IMListIter next = SIZE_MAX;
    ASSERT_EQ(IMListErase(list.get(), middle, &next), IMLIST_OK);
    EXPECT_EQ(next, last);
    EXPECT_FALSE(IMListIterValid(list.get(), middle));
    ASSERT_EQ(IMListErase(list.get(), last, &next), IMLIST_OK);
    EXPECT_EQ(next, IMListEnd(list.get()));
    CheckList(list.get(), {1});
}

TEST(Iterators, RejectsNullValuesFreeSlotsAndInvalidIndices) {
    auto list = MakeList(4);
    int value = 42;
    ASSERT_EQ(IMListPushBack(list.get(), &value), IMLIST_OK);
    ASSERT_EQ(IMListPushBack(list.get(), &value), IMLIST_OK);

    IMListIter erased = IMListBack(list.get());
    ASSERT_EQ(IMListPopBack(list.get()), IMLIST_OK);

    EXPECT_EQ(IMListPushFront(list.get(), nullptr), IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListInsertAfter(list.get(), IMListBegin(list.get()), nullptr, nullptr),
              IMLIST_INVALID_ARGUMENT);
    EXPECT_EQ(IMListInsertAfter(list.get(), IMListEnd(list.get()), &value, nullptr),
              IMLIST_INVALID_ITERATOR);

    for (IMListIter iter : {erased, size_t{4}, size_t{5}, SIZE_MAX}) {
        EXPECT_FALSE(IMListIterValid(list.get(), iter));
        EXPECT_EQ(IMListValue(list.get(), iter), nullptr);
        EXPECT_EQ(IMListConstValue(list.get(), iter), nullptr);
        EXPECT_EQ(IMListNext(list.get(), iter), IMListEnd(list.get()));
        EXPECT_EQ(IMListPrev(list.get(), iter), IMListEnd(list.get()));
        EXPECT_EQ(IMListInsertBefore(list.get(), iter, &value, nullptr), IMLIST_INVALID_ITERATOR);
        EXPECT_EQ(IMListInsertAfter(list.get(), iter, &value, nullptr), IMLIST_INVALID_ITERATOR);
        EXPECT_EQ(IMListErase(list.get(), iter, nullptr), IMLIST_INVALID_ITERATOR);
    }

    CheckList(list.get(), {42});
}

TEST(Iterators, EraseWhileTraversing) {
    auto list = MakeList(0);
    for (int i = 0; i < 10; ++i) {
        ASSERT_EQ(IMListPushBack(list.get(), &i), IMLIST_OK);
    }

    IMListIter iter = IMListBegin(list.get());
    for (int i = 0; i < 10; ++i) {
        ASSERT_TRUE(IMListIterValid(list.get(), iter));
        if (i % 2 == 0) {
            ASSERT_EQ(IMListErase(list.get(), iter, &iter), IMLIST_OK);
        } else {
            iter = IMListNext(list.get(), iter);
        }
    }

    EXPECT_EQ(iter, IMListEnd(list.get()));
    CheckList(list.get(), {1, 3, 5, 7, 9});
}

TEST(Capacity, ReservePreservesIndicesAndReusesAllSlots) {
    auto list = MakeList(4);
    for (int i = 0; i < 4; ++i) {
        ASSERT_EQ(IMListPushBack(list.get(), &i), IMLIST_OK);
    }

    ASSERT_EQ(IMListPopFront(list.get()), IMLIST_OK);
    IMListIter tail = IMListBack(list.get());
    ASSERT_EQ(IMListReserve(list.get(), 9), IMLIST_OK);
    ASSERT_EQ(IMListReserve(list.get(), 2), IMLIST_OK);
    EXPECT_EQ(IMListReserve(list.get(), SIZE_MAX), IMLIST_SIZE_OVERFLOW);
    EXPECT_EQ(IMListBack(list.get()), tail);
    CheckList(list.get(), {1, 2, 3});
    for (int i = 4; i <= 9; ++i) {
        ASSERT_EQ(IMListPushBack(list.get(), &i), IMLIST_OK);
    }

    EXPECT_EQ(IMListCapacity(list.get()), 9u);
    CheckList(list.get(), {1, 2, 3, 4, 5, 6, 7, 8, 9});
}

TEST(Capacity, ShrinkFragmentedThenEmptyAndGrowAgain) {
    auto list = MakeList(12);
    for (int i = 0; i < 5; ++i) {
        ASSERT_EQ(IMListPushFront(list.get(), &i), IMLIST_OK);
    }

    ASSERT_EQ(IMListErase(list.get(), IMListAt(list.get(), 2), nullptr), IMLIST_OK);
    ASSERT_EQ(IMListShrinkToFit(list.get()), IMLIST_OK);
    EXPECT_EQ(IMListCapacity(list.get()), 4u);
    CheckList(list.get(), {4, 3, 1, 0});
    IMListClear(list.get());
    ASSERT_EQ(IMListShrinkToFit(list.get()), IMLIST_OK);
    EXPECT_EQ(IMListCapacity(list.get()), 0u);

    int value = 8;
    ASSERT_EQ(IMListPushBack(list.get(), &value), IMLIST_OK);
    CheckList(list.get(), {8});
}

class GroupingTest : public testing::TestWithParam<bool> {};

TEST_P(GroupingTest, PreservesOrderForAllSixSlotLayouts) {
    for (size_t order = 0; order < 720; ++order) {
        for (unsigned int mask = 0; mask < 64; ++mask) {
            SCOPED_TRACE(testing::Message() << "order=" << order << ", mask=" << mask);
            auto list = MakeList(6);
            std::vector<int> expected;
            IMListIter slots[6] = {};
            size_t choices = order;

            for (int i = 0; i < 6; ++i) {
                size_t count = expected.size() + 1;
                size_t pos = choices % count;
                choices /= count;
                IMListIter before = IMListAt(list.get(), pos);
                ASSERT_EQ(IMListInsertBefore(list.get(), before, &i, &slots[i]), IMLIST_OK);
                expected.insert(expected.begin() + static_cast<std::ptrdiff_t>(pos), i);
            }

            for (size_t i = 0; i < 6; ++i) {
                if ((mask & (1u << i)) != 0) {
                    ASSERT_EQ(IMListErase(list.get(), slots[i], nullptr), IMLIST_OK);
                }
            }

            expected.erase(std::remove_if(expected.begin(), expected.end(), [mask](int i) {
                return (mask & (1u << i)) != 0;
            }), expected.end());

            for (int pass = 0; pass < 2; ++pass) {
                IMListErr result = GetParam() ? IMListLinearize(list.get()) : IMListCompact(list.get());
                ASSERT_EQ(result, IMLIST_OK);
                ASSERT_EQ(IMListCapacity(list.get()), 6u);
                ASSERT_NO_FATAL_FAILURE(CheckList(list.get(), expected));

                for (size_t i = 0; i < expected.size(); ++i) {
                    IMListIter iter = IMListAt(list.get(), i);
                    ASSERT_LE(iter, expected.size());
                    if (GetParam()) {
                        ASSERT_EQ(iter, i + 1);
                    }
                }
            }

            while (expected.size() < 6) {
                int value = 99;
                ASSERT_EQ(IMListPushBack(list.get(), &value), IMLIST_OK);
                expected.push_back(value);
            }

            ASSERT_EQ(IMListCapacity(list.get()), 6u);
            ASSERT_NO_FATAL_FAILURE(CheckList(list.get(), expected));
        }
    }
}

INSTANTIATE_TEST_SUITE_P(Algorithms, GroupingTest, testing::Bool(),
    [](const testing::TestParamInfo<bool>& parameter) {
    return parameter.param ? "Linearize" : "Compact";
});

TEST(Model, MixedOperationsMatchVector) {
    auto list = MakeList(0);
    std::vector<int> expected;
    std::mt19937 random(42);

    for (int step = 0; step < 10000; ++step) {
        SCOPED_TRACE(step);
        size_t size = expected.size();
        size_t pos = size == 0 ? 0 : random() % size;
        IMListIter iter = IMListAt(list.get(), pos);
        auto it = expected.begin() + static_cast<std::ptrdiff_t>(pos);

        switch (size == 0 ? 0 : random() % 12) {
            case 0:
                ASSERT_EQ(IMListPushBack(list.get(), &step), IMLIST_OK);
                expected.push_back(step);
                break;
            case 1:
                ASSERT_EQ(IMListPushFront(list.get(), &step), IMLIST_OK);
                expected.insert(expected.begin(), step);
                break;
            case 2:
                ASSERT_EQ(IMListInsertBefore(list.get(), iter, &step, nullptr), IMLIST_OK);
                expected.insert(it, step);
                break;
            case 3:
                ASSERT_EQ(IMListInsertAfter(list.get(), iter, &step, nullptr), IMLIST_OK);
                expected.insert(it + 1, step);
                break;
            case 4:
                ASSERT_EQ(IMListPopFront(list.get()), IMLIST_OK);
                expected.erase(expected.begin());
                break;
            case 5:
                ASSERT_EQ(IMListPopBack(list.get()), IMLIST_OK);
                expected.pop_back();
                break;
            case 6:
            case 7:
                ASSERT_EQ(IMListErase(list.get(), iter, nullptr), IMLIST_OK);
                expected.erase(it);
                break;
            case 8:
                ASSERT_EQ(IMListCompact(list.get()), IMLIST_OK);
                break;
            case 9:
                ASSERT_EQ(IMListLinearize(list.get()), IMLIST_OK);
                break;
            case 10:
                ASSERT_EQ(IMListReserve(list.get(), size + random() % 32), IMLIST_OK);
                break;
            case 11:
                ASSERT_EQ(IMListShrinkToFit(list.get()), IMLIST_OK);
                ASSERT_EQ(IMListCapacity(list.get()), size);
                break;
        }

        ASSERT_NO_FATAL_FAILURE(CheckList(list.get(), expected));
    }
}

TEST(Debug, DotExportAndInvalidArguments) {
    auto list = MakeList(2);
    int value = 7;
    ASSERT_EQ(IMListPushBack(list.get(), &value), IMLIST_OK);
    EXPECT_EQ(IMListWriteDot(nullptr, ""), -1);
    EXPECT_EQ(IMListWriteDot(list.get(), nullptr), -1);
    EXPECT_EQ(IMListWriteDot(list.get(), ""), -1);

    const char* path = "imlist_test.dot";
    ASSERT_EQ(IMListWriteDot(list.get(), path), 0);

    std::ifstream stream(path);
    ASSERT_TRUE(stream.is_open());

    std::ostringstream contents;
    contents << stream.rdbuf();
    stream.close();
    EXPECT_EQ(std::remove(path), 0);

    const std::string dot = contents.str();

    EXPECT_NE(dot.find("digraph List"), std::string::npos);
    EXPECT_NE(dot.find("Ridx: 0 | Lidx: NIL"), std::string::npos);
    EXPECT_NE(dot.find("Ridx: 1 | Lidx: 0"), std::string::npos);
    EXPECT_NE(dot.find("Ridx: 2 | Lidx: NIL"), std::string::npos);

    EXPECT_NE(dot.find("head -> node1"), std::string::npos);
    EXPECT_NE(dot.find("tail -> node1:f0"), std::string::npos);
    EXPECT_NE(dot.find("free -> node2"), std::string::npos);
    EXPECT_NE(dot.find("node0:f3 -> node1:f2 [color=green, dir=both"),
              std::string::npos);
    EXPECT_NE(dot.find("node2:f2 -> nodeNIL"), std::string::npos);

    CheckList(list.get(), {7});
}

} // namespace
