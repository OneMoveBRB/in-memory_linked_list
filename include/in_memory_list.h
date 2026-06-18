#ifndef IN_MEMORY_LIST_H
#define IN_MEMORY_LIST_H

#include <stddef.h>

typedef InMemoryList InMemoryList;

typedef enum InMemoryListErr {
    LIST_OK,
    LIST_OVERFLOW,
    LIST_UNDERFLOW,
    LIST_CALLOC_FAILED,
    LIST_REALLOC_FAILED,
    LIST_WRONG_CAPACITY
} InMemoryListErr;

InMemoryList* InMemoryListCtr(size_t capacity, const size_t element_size);
InMemoryList* InMemoryListDtr(InMemoryList* list);

#endif /* IN_MEMORY_LIST_H */