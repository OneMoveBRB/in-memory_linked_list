#ifndef IN_MEMORY_LIST_PRIVATE_H
#define IN_MEMORY_LIST_PRIVATE_H

#include "in_memory_list.h"

#define NIL 0xBAD

typedef struct Node {
    void*  value;
    size_t next;
    size_t prev;
} Node;

typedef struct IMList {
    Node*  nodes;
    size_t size;
    size_t capacity;
    size_t element_size;
    size_t free_head;
} IMList;

IMListErr RealInsertAfter(IMList* list, size_t idx, void* value);
IMListErr RealDeleteAt(IMList* list, size_t idx);
IMListErr RealLinearization(IMList* list, size_t new_capacity);
IMListErr GroupNodes(IMList* list);
size_t    RealBegin(IMList* list);
size_t    RealEnd(IMList* list);
size_t    RealNext(IMList* list, size_t idx);

#endif /* IN_MEMORY_LIST_PRIVATE_H */
