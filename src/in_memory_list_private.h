#ifndef IN_MEMORY_LIST_PRIVATE_H
#define IN_MEMORY_LIST_PRIVATE_H

#include "in_memory_list.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NIL SIZE_MAX

static const size_t kDummyElemIdx = 0;
static const size_t kInitCapacity = 8;
static const size_t kExpMul       = 2;

typedef struct Node {
    void*  value;
    size_t next;
    size_t prev;
} Node;

struct IMList {
    Node*  nodes;
    size_t size;
    size_t capacity;
    size_t element_size;
    size_t free_head;
};

void      InitFreeNodes(IMList* list, size_t first, size_t next);
IMListErr RealInsertAfter(IMList* list, size_t idx, void* value);
IMListErr RealDeleteAt(IMList* list, size_t idx);
IMListErr Linearization(IMList* list, size_t new_capacity);
IMListErr GroupNodes(IMList* list);
size_t    RealBegin(IMList* list);
size_t    RealEnd(IMList* list);
size_t    RealNext(IMList* list, size_t idx);

#ifdef __cplusplus
}
#endif

#endif /* IN_MEMORY_LIST_PRIVATE_H */
