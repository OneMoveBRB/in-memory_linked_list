#ifndef IN_MEMORY_LIST_H
#define IN_MEMORY_LIST_H

#include <stddef.h>

typedef struct IMList IMList;

typedef enum IMListErr {
    LIST_OK,
    LIST_OVERFLOW,
    LIST_UNDERFLOW,
    LIST_CALLOC_FAILED,
    LIST_REALLOC_FAILED,
    LIST_WRONG_CAPACITY,
    LIST_INVALID_NODE
} IMListErr;

IMList*   IMListCtr(size_t capacity, const size_t element_size);
IMListErr IMListReallocUp(IMList* list);
IMListErr IMListReallocDown(IMList* list);
IMList*   IMListDtr(IMList* list);

IMListErr IMListLinearization(IMList* list, size_t new_capacity);

size_t    IMListFront(IMList* list);
size_t    IMListNext(IMList* list, size_t idx);
size_t    IMListEnd(IMList* list);
size_t    IMListGetSize(IMList* list);
void*     IMListGetValue(IMList* list, size_t idx);
void      IMLForEach(IMList* list, void (*callback)(void* value));

IMListErr IMListInMemoryInsert(IMList* list, size_t idx, void* value);
IMListErr IMListLogicInsert(IMList* list, size_t idx, void* value);
IMListErr IMListLogicPushBack(IMList* list, void* value);
IMListErr IMListLogicPushFront(IMList* list, void* value);

IMListErr IMListInMemoryErase(IMList* list, size_t idx);
IMListErr IMListLogicErase(IMList* list, size_t idx);
IMListErr IMListLogicPopBack(IMList* list);
IMListErr IMListLogicPopFront(IMList* list);

#endif /* IN_MEMORY_LIST_H */
