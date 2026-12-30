#ifndef IN_MEMORY_LIST_INTERNAL_H
#define IN_MEMORY_LIST_INTERNAL_H

#include <assert.h>

#include "in_memory_list.h"

#define IMLIST_NIL SIZE_MAX

static const size_t kDummyElemIdx = 0;

typedef struct IMListNode {
    size_t next;
    size_t prev;
} IMListNode;

struct IMList {
    IMListNode* nodes;
    unsigned char* values;
    size_t size;
    size_t capacity;
    size_t element_size;
    size_t free_head;
    bool is_linearized;
};

static inline size_t MaxCapacity(size_t element_size) {
    assert(element_size != 0);

    size_t node_limit  = SIZE_MAX / sizeof(IMListNode) - 1;
    size_t value_limit = SIZE_MAX / element_size;

    return node_limit < value_limit ? node_limit : value_limit;
}

static inline unsigned char* RealValue(const IMList* list, size_t node) {
    assert(node > kDummyElemIdx && node <= list->capacity);
    return list->values + (node - 1) * list->element_size;
}

static inline size_t RealBegin(const IMList* list) {
    return list->nodes[kDummyElemIdx].next;
}

static inline size_t RealBack(const IMList* list) {
    return list->nodes[kDummyElemIdx].prev;
}

static inline size_t RealNext(const IMList* list, size_t node) {
    assert(node <= list->capacity);
    return list->nodes[node].next;
}

static inline size_t RealPrev(const IMList* list, size_t node) {
    assert(node <= list->capacity);
    return list->nodes[node].prev;
}

#endif /* IN_MEMORY_LIST_INTERNAL_H */
