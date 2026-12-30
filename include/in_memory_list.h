#ifndef IN_MEMORY_LIST_H
#define IN_MEMORY_LIST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

typedef struct IMList IMList;
typedef size_t IMListIter;

typedef void (*IMListCallback)(void* value, void* context);

typedef enum IMListErr {
    IMLIST_OK               = 0,
    IMLIST_SIZE_OVERFLOW    = 1,
    IMLIST_UNDERFLOW        = 2,
    IMLIST_ALLOC_FAILED     = 3,
    IMLIST_INVALID_CAPACITY = 4,
    IMLIST_INVALID_ITERATOR = 5,
    IMLIST_INVALID_ARGUMENT = 6
} IMListErr;

IMList* IMListCreate(size_t capacity, size_t element_size);
void    IMListDestroy(IMList* list);
void    IMListClear(IMList* list);

size_t IMListSize(const IMList* list);
size_t IMListCapacity(const IMList* list);

static inline bool IMListEmpty(const IMList* list) {
    return IMListSize(list) == 0;
}

IMListErr IMListReserve(IMList* list, size_t capacity);
IMListErr IMListShrinkToFit(IMList* list);

IMListIter IMListBegin(const IMList* list);
static inline IMListIter IMListEnd(const IMList* list) {
    (void)list;
    return 0;
}
IMListIter IMListBack(const IMList* list);
IMListIter IMListNext(const IMList* list, IMListIter iter);
IMListIter IMListPrev(const IMList* list, IMListIter iter);
bool       IMListIterValid(const IMList* list, IMListIter iter);

void*       IMListValue(IMList* list, IMListIter iter);
const void* IMListConstValue(const IMList* list, IMListIter iter);
IMListIter  IMListAt(const IMList* list, size_t position);

IMListErr IMListInsertBefore(IMList* list, IMListIter position,
                             const void* value, IMListIter* inserted);
IMListErr IMListInsertAfter(IMList* list, IMListIter position,
                            const void* value, IMListIter* inserted);
IMListErr IMListErase(IMList* list, IMListIter iter, IMListIter* next);
static inline IMListErr IMListPushBack(IMList* list, const void* value) {
    return IMListInsertBefore(list, 0, value, NULL);
}
static inline IMListErr IMListPushFront(IMList* list, const void* value) {
    return IMListInsertBefore(list, IMListBegin(list), value, NULL);
}
IMListErr IMListPopBack(IMList* list);
IMListErr IMListPopFront(IMList* list);
IMListErr IMListCompact(IMList* list);
IMListErr IMListLinearize(IMList* list);

void IMListForEach(IMList* list, IMListCallback callback, void* context);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* IN_MEMORY_LIST_H */
