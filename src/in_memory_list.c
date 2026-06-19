#include "../include/in_memory_list.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "../include/in_memory_list_private.h"

#define FREE(ptr)               \
    do {                        \
        free(ptr);              \
        ptr = NULL;             \
    } while (0);

static const unsigned int kInitCapacity = 8;
static const unsigned int kDummyElemIdx = 0;
static const unsigned int kExpMul       = 2;

IMList* IMListCtr(size_t capacity, const size_t element_size) {
    IMList* list = (IMList*)calloc(1, sizeof(IMList));
    if (list == NULL) {
        return NULL;
    }

    capacity = (capacity == 0) ? kInitCapacity : capacity;

    list->size = 1;
    list->capacity = capacity;
    list->element_size = element_size;
    list->nodes = (Node*)calloc(capacity, sizeof(Node));
    if (list->nodes == NULL) {
        FREE(list);
        return NULL;
    }

    list->nodes[kDummyElemIdx].next = kDummyElemIdx;
    list->nodes[kDummyElemIdx].prev = kDummyElemIdx;

    list->free_head = 1;
    for (size_t i = 1; i < capacity - 1; i++) {
        list->nodes[i].next = i + 1;
        list->nodes[i].prev = NIL;
    }

    list->nodes[capacity - 1].next = NIL;
    list->nodes[capacity - 1].prev = NIL;

    return list;
}

IMListErr IMListReallocUp(IMList* list) {
    assert( list != NULL );

    size_t new_capacity = list->capacity * kExpMul;
    Node* new_nodes = (Node*)realloc(list->nodes, new_capacity * sizeof(Node));
    if (new_nodes == NULL) {
        return LIST_REALLOC_FAILED;
    }

    list->capacity = new_capacity;
    list->nodes = new_nodes;

    for (size_t i = list->size; i < new_capacity - 1; i++) {
        list->nodes[i].value = NULL;
        list->nodes[i].next  = i + 1;
        list->nodes[i].prev  = NIL;
    }

    list->nodes[new_capacity - 1].value = NULL;
    list->nodes[new_capacity - 1].next  = list->free_head;
    list->nodes[new_capacity - 1].prev  = NIL;

    list->free_head = list->size;

    return LIST_OK;
}

IMListErr IMListReallocDown(IMList* list) {
    assert( list != NULL );
    
    size_t new_capacity = list->capacity / kExpMul;

    return RealLinearization(list, new_capacity);
}

IMList* IMListDtr(IMList* list) {
    if (list == NULL) {
        return NULL;
    }

    for (size_t node = 0; node < list->capacity; node++) {
        if (list->nodes[node].prev != NIL) {
            FREE(list->nodes[node].value);
        }
    }

    FREE(list->nodes);
    FREE(list);

    return NULL;
}

IMListErr IMListLinearization(IMList* list, size_t new_capacity) {
    assert( list != NULL );

    return RealLinearization(list, new_capacity + 1);
}

size_t IMListFront(IMList* list) {
    assert( list != NULL );

    return RealBegin(list) - 1;
}

size_t IMListNext(IMList* list, size_t idx) {
    assert( list != NULL );

    return RealNext(list, idx + 1) - 1;
}

size_t IMListEnd(IMList* list) {
    assert( list != NULL );

    return RealEnd(list) - 1;
}

size_t IMListGetSize(IMList* list) {
    assert( list != NULL );
    
    return list->size - 1;
}

void* IMListGetValue(IMList* list, size_t idx) {
    assert( list != NULL );

    if (idx + 1 >= list->capacity) {
        return NULL;
    }
    
    return list->nodes[idx + 1].value;
}

void IMLForEach(IMList* list, void (*callback)(void* value)) {
    assert( list != NULL );
    assert( callback != NULL );

    for (size_t node_idx = RealBegin(list); node_idx != kDummyElemIdx; 
                node_idx = RealNext(list, node_idx)) {
        callback(list->nodes[node_idx].value);
    }
}

IMListErr IMListInMemoryInsert(IMList* list, size_t idx, void* value) {
    assert( list != NULL );

    return RealInsertAfter(list, idx, value);
}

IMListErr IMListLogicInsert(IMList* list, size_t idx, void* value) {
    assert( list != NULL );

    size_t node_cnt = 0;
    size_t current = RealBegin(list);
    while (node_cnt < idx && current != kDummyElemIdx) {
        ++node_cnt;
        current = RealNext(list, current);
    }    

    return RealInsertAfter(list, list->nodes[current].prev, value);
}

IMListErr IMListLogicPushBack(IMList* list, void* value) {
    assert( list != NULL );

    return RealInsertAfter(list, RealEnd(list), value);
}

IMListErr IMListLogicPushFront(IMList* list, void* value) {
    assert( list != NULL );

    return RealInsertAfter(list, kDummyElemIdx, value);
}

IMListErr IMListInMemoryErase(IMList* list, size_t idx) {
    assert( list != NULL );

    return RealDeleteAt(list, idx + 1);
}

IMListErr IMListLogicErase(IMList* list, size_t idx) {
    assert( list != NULL );

    size_t node_cnt = 0;
    size_t current = RealBegin(list);
    while (node_cnt < idx && current != kDummyElemIdx) {
        ++node_cnt;
        current = RealNext(list, current);
    }

    return RealDeleteAt(list, current);
}

IMListErr IMListLogicPopBack(IMList* list) {
    assert( list != NULL );

    return RealDeleteAt(list, RealEnd(list));
}

IMListErr IMListLogicPopFront(IMList* list) {
    assert( list != NULL );

    return RealDeleteAt(list, RealBegin(list));
}
