#include "in_memory_list.h"

#include <assert.h>
#include <stdlib.h>

#include "in_memory_list_private.h"

static size_t RealNodeAt(IMList* list, size_t idx);
static size_t UserIndex(size_t node);

IMList* IMListCtr(size_t capacity, const size_t element_size) {
    capacity = (capacity == 0) ? kInitCapacity : capacity;
    if (element_size == 0 || capacity >= SIZE_MAX / sizeof(Node)) {
        return NULL;
    }

    IMList* list = (IMList*)calloc(1, sizeof(IMList));
    if (list == NULL) {
        return NULL;
    }

    list->size         = 1;
    list->capacity     = capacity + 1;
    list->element_size = element_size;
    list->nodes        = (Node*)calloc(list->capacity, sizeof(Node));
    if (list->nodes == NULL) {
        free(list);
        return NULL;
    }

    list->nodes[kDummyElemIdx].value = NULL;
    list->nodes[kDummyElemIdx].next  = kDummyElemIdx;
    list->nodes[kDummyElemIdx].prev  = kDummyElemIdx;
    InitFreeNodes(list, 1, NIL);

    return list;
}

IMList* IMListDtr(IMList* list) {
    if (list == NULL) {
        return NULL;
    }

    for (size_t node = 1; node < list->capacity; node++) {
        free(list->nodes[node].value);
    }

    free(list->nodes);
    free(list);

    return NULL;
}

IMListErr IMListReallocUp(IMList* list) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    size_t capacity = IMListGetCapacity(list);
    if (capacity > (SIZE_MAX / sizeof(Node) - 1) / kExpMul) {
        return LIST_OVERFLOW;
    }

    size_t old_capacity = list->capacity;
    size_t new_capacity = (capacity == 0) ? 2 : capacity * kExpMul + 1;
    Node*  new_nodes    = (Node*)realloc(list->nodes, new_capacity * sizeof(Node));
    if (new_nodes == NULL) {
        return LIST_REALLOC_FAILED;
    }

    list->capacity = new_capacity;
    list->nodes    = new_nodes;
    InitFreeNodes(list, old_capacity, list->free_head);

    return LIST_OK;
}

IMListErr IMListReallocDown(IMList* list) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    return IMListLinearization(list, IMListGetCapacity(list) / kExpMul);
}

IMListErr IMListLinearization(IMList* list, size_t new_capacity) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    if (new_capacity >= SIZE_MAX / sizeof(Node)) {
        return LIST_OVERFLOW;
    }

    return Linearization(list, new_capacity + 1);
}

IMListErr IMListGroupNodes(IMList* list) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    return GroupNodes(list);
}

static size_t UserIndex(size_t node) {
    return (node == kDummyElemIdx) ? IMLIST_NPOS : node - 1;
}

size_t IMListFront(IMList* list) {
    return (list == NULL) ? IMLIST_NPOS : UserIndex(RealBegin(list));
}

size_t IMListNext(IMList* list, size_t idx) {
    if (idx >= IMListGetCapacity(list) || list->nodes[idx + 1].prev == NIL) {
        return IMLIST_NPOS;
    }

    return UserIndex(RealNext(list, idx + 1));
}

size_t IMListEnd(IMList* list) {
    return (list == NULL) ? IMLIST_NPOS : UserIndex(RealEnd(list));
}

size_t IMListGetSize(IMList* list) {
    return (list == NULL) ? 0 : list->size - 1;
}

size_t IMListGetCapacity(IMList* list) {
    return (list == NULL) ? 0 : list->capacity - 1;
}

void* IMListGetValue(IMList* list, size_t idx) {
    if (idx >= IMListGetCapacity(list) || list->nodes[idx + 1].prev == NIL) {
        return NULL;
    }

    return list->nodes[idx + 1].value;
}

void IMLForEach(IMList* list, void (*callback)(void* value)) {
    if (list == NULL || callback == NULL) {
        return;
    }

    for (size_t node = RealBegin(list); node != kDummyElemIdx; node = RealNext(list, node)) {
        callback(list->nodes[node].value);
    }
}

IMListErr IMListInMemoryInsert(IMList* list, size_t idx, void* value) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    return RealInsertAfter(list, idx, value);
}

static size_t RealNodeAt(IMList* list, size_t idx) {
    assert( list != NULL );
    assert( idx <= IMListGetSize(list) );

    size_t size = IMListGetSize(list);
    if (idx < size / 2) {
        size_t current = RealBegin(list);
        for (size_t i = 0; i < idx; i++) {
            current = RealNext(list, current);
        }

        return current;
    }

    size_t current = kDummyElemIdx;
    for (size_t i = size; i > idx; i--) {
        current = list->nodes[current].prev;
    }

    return current;
}

IMListErr IMListLogicInsert(IMList* list, size_t idx, void* value) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    if (idx > IMListGetSize(list)) {
        return LIST_INVALID_NODE;
    }

    size_t current = RealNodeAt(list, idx);

    return RealInsertAfter(list, list->nodes[current].prev, value);
}

IMListErr IMListLogicPushBack(IMList* list, void* value) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    return RealInsertAfter(list, RealEnd(list), value);
}

IMListErr IMListLogicPushFront(IMList* list, void* value) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    return RealInsertAfter(list, kDummyElemIdx, value);
}

IMListErr IMListInMemoryErase(IMList* list, size_t idx) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    if (idx >= IMListGetCapacity(list)) {
        return LIST_INVALID_NODE;
    }

    return RealDeleteAt(list, idx + 1);
}

IMListErr IMListLogicErase(IMList* list, size_t idx) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    if (IMListGetSize(list) == 0) {
        return LIST_UNDERFLOW;
    }

    if (idx >= IMListGetSize(list)) {
        return LIST_INVALID_NODE;
    }

    return RealDeleteAt(list, RealNodeAt(list, idx));
}

IMListErr IMListLogicPopBack(IMList* list) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    return RealDeleteAt(list, RealEnd(list));
}

IMListErr IMListLogicPopFront(IMList* list) {
    if (list == NULL) {
        return LIST_INVALID_ARGUMENT;
    }

    return RealDeleteAt(list, RealBegin(list));
}
