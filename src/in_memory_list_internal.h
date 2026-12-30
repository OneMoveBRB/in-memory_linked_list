#ifndef IN_MEMORY_LIST_INTERNAL_H
#define IN_MEMORY_LIST_INTERNAL_H

#include <assert.h>

#include "in_memory_list.h"

#define IMLIST_NIL SIZE_MAX

static const size_t kDummyElemIdx = 0;

typedef struct IMListNode {
    void* value;
    size_t next;
    size_t prev;
} IMListNode;

struct IMList {
    IMListNode* nodes;
    size_t size;
    size_t capacity;
    size_t element_size;
    size_t free_head;
    bool is_linearized;
};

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
