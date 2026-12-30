#include <memory>

#include <gtest/gtest.h>

#include "in_memory_list.h"
#include "in_memory_list_debug.h"

static size_t fail_malloc_at = 0;
static bool fail_realloc = false;

extern "C" void* __real_malloc(size_t size);
extern "C" void* __real_realloc(void* ptr, size_t size);

extern "C" void* __wrap_malloc(size_t size) {
    if (fail_malloc_at != 0 && --fail_malloc_at == 0) {
        return nullptr;
    }

    return __real_malloc(size);
}

extern "C" void* __wrap_realloc(void* ptr, size_t size) {
    if (fail_realloc) {
        fail_realloc = false;
        return nullptr;
    }

    return __real_realloc(ptr, size);
}

namespace {

using ListPtr = std::unique_ptr<IMList, decltype(&IMListDestroy)>;

TEST(Allocation, CreationHandlesAllAllocationFailures) {
    for (size_t call = 1; call <= 3; ++call) {
        fail_malloc_at = call;
        ListPtr list(IMListCreate(8, sizeof(int)), IMListDestroy);
        fail_malloc_at = 0;
        EXPECT_EQ(list, nullptr);
    }
}

TEST(Allocation, FailedCopyAndGrowthLeaveListUsable) {
    ListPtr list(IMListCreate(1, sizeof(int)), IMListDestroy);
    int value = 42;

    ASSERT_EQ(IMListPushBack(list.get(), &value), IMLIST_OK);
    const void* first = IMListConstValue(list.get(), IMListBegin(list.get()));

    for (size_t call = 1; call <= 2; ++call) {
        fail_malloc_at = call;
        IMListErr result = IMListPushFront(list.get(), first);
        fail_malloc_at = 0;
        EXPECT_EQ(result, IMLIST_ALLOC_FAILED);
        EXPECT_EQ(IMListSize(list.get()), 1u);
        EXPECT_EQ(IMListCapacity(list.get()), 1u);
        EXPECT_EQ(IMListConstValue(list.get(), IMListBegin(list.get())), first);
        EXPECT_TRUE(IMListVerify(list.get()));
    }

    fail_realloc = true;
    IMListErr result = IMListPushFront(list.get(), first);
    fail_realloc = false;
    EXPECT_EQ(result, IMLIST_ALLOC_FAILED);
    EXPECT_EQ(IMListSize(list.get()), 1u);
    EXPECT_EQ(IMListCapacity(list.get()), 1u);
    EXPECT_EQ(IMListConstValue(list.get(), IMListBegin(list.get())), first);
    EXPECT_TRUE(IMListVerify(list.get()));
    EXPECT_EQ(IMListPushBack(list.get(), &value), IMLIST_OK);
}

TEST(Allocation, FailedRebuildPreservesOrderAndCapacity) {
    ListPtr list(IMListCreate(8, sizeof(int)), IMListDestroy);
    for (int i = 0; i < 3; ++i) {
        ASSERT_EQ(IMListPushFront(list.get(), &i), IMLIST_OK);
    }

    for (auto rebuild : {IMListLinearize, IMListShrinkToFit}) {
        for (size_t call = 1; call <= 2; ++call) {
            fail_malloc_at = call;
            IMListErr result = rebuild(list.get());
            fail_malloc_at = 0;
            EXPECT_EQ(result, IMLIST_ALLOC_FAILED);
            EXPECT_EQ(IMListCapacity(list.get()), 8u);
            EXPECT_EQ(IMListSize(list.get()), 3u);
            ASSERT_TRUE(IMListVerify(list.get()));
            for (int i = 0; i < 3; ++i) {
                IMListIter iter = IMListAt(list.get(), static_cast<size_t>(i));
                const void* value = IMListConstValue(list.get(), iter);
                ASSERT_NE(value, nullptr);
                EXPECT_EQ(*static_cast<const int*>(value), 2 - i);
            }
        }
    }

    EXPECT_EQ(IMListShrinkToFit(list.get()), IMLIST_OK);
}

} // namespace
