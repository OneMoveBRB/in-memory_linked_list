#include "../include/in_memory_list.h"

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#define FREE(ptr)               \
    do {                        \
        free(ptr);              \
        ptr = NULL;             \
    } while (0);

typedef struct Node {
    void*  value;
    size_t next;
    size_t prev;
} Node;

typedef struct InMemoryList {
    Node*  nodes;
    size_t size;
    size_t capacity;
    size_t element_size;
    size_t free_head;
} InMemoryList;

const unsigned int kInitCapacity = 8;
const unsigned int kDummyElemIdx = 0;
const unsigned int kNIL          = 0xBAD;
const unsigned int kExpMul       = 2;
const unsigned int kShrMul       = 4;

static InMemoryListErr RealInsertAfter(InMemoryList* list, size_t idx, void* value);
static InMemoryListErr RealDeleteAt(InMemoryList* list, size_t idx);
static size_t          RealBegin(InMemoryList* list);
static size_t          RealEnd(InMemoryList* list);
static size_t          RealNext(InMemoryList* list, size_t node);

InMemoryList* InMemoryListCtr(size_t capacity, const size_t element_size) {
    InMemoryList* list = (InMemoryList*)calloc(1, sizeof(InMemoryList));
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
        list->nodes[i].prev = kNIL;
    }

    return list;
}

InMemoryListErr InMemoryListReallocUp(InMemoryList* list) {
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
        list->nodes[i].prev  = kNIL;
    }

    list->nodes[new_capacity - 1].value = NULL;
    list->nodes[new_capacity - 1].next  = list->free_head;
    list->nodes[new_capacity - 1].prev  = kNIL;

    list->free_head = list->size;

    return LIST_OK;
}

InMemoryListErr InMemoryListReallocDown(InMemoryList* list) {
    assert( list != NULL );

    //TODO - Linearization

    size_t new_capacity = list->capacity / kExpMul;
    Node* new_nodes = (Node*)realloc(list->nodes, new_capacity * sizeof(Node));
    if (new_nodes == NULL) {
        return LIST_REALLOC_FAILED;
    }

    list->capacity = new_capacity;
    list->nodes = new_nodes;

    for (size_t i = list->size; i < new_capacity - 1; i++) {
        list->nodes[i].value = NULL;
        list->nodes[i].next  = i + 1;
        list->nodes[i].prev  = kNIL;
    }

    list->nodes[new_capacity - 1].value = NULL;
    list->nodes[new_capacity - 1].next  = list->free_head;
    list->nodes[new_capacity - 1].prev  = kNIL;

    list->free_head = list->size;

    return LIST_OK;
}

InMemoryList* InMemoryListDtr(InMemoryList* list) {
    if (list == NULL) {
        return NULL;
    }

    // FIXME

    FREE(list->nodes);
    FREE(list);

    return NULL;
}

static InMemoryListErr RealInsertAfter(InMemoryList* list, size_t idx, void* value) {
    assert( list != NULL );

    if (list->size == list->capacity) {
        if (ListReallocUp(list) == LIST_REALLOC_FAILED) {
            return LIST_OVERFLOW;
        }
    }

    size_t prev_position = idx;
    Node*  prev_node     = &list->nodes[prev_position];

    size_t next_position = prev_node->next;
    Node*  next_node     = &list->nodes[next_position];

    size_t free_position = list->free_head;
    Node*  free_node     = &list->nodes[free_position];

    list->free_head = free_node->next;

    free_node->value = calloc(1, list->element_size);
    memcpy(free_node->value, value, list->element_size);

    prev_node->next = free_position;
    free_node->prev = prev_position;

    next_node->prev = free_position;
    free_node->next = next_position;

    ++list->size;

    return LIST_OK;
}

static InMemoryListErr RealDeleteAt(InMemoryList* list, size_t idx) {
    assert( list != NULL );

    if (list->size == 0) {
        return LIST_UNDERFLOW;
    }

    if (list->size <= list->capacity / kShrMul) {

    }

    size_t del_position = idx;
    Node*  del_node     = &list->nodes[del_position];
    
    size_t prev_position = del_node->prev;
    Node*  prev_node     = &list->nodes[prev_position];
    
    size_t next_position = del_node->next;
    Node*  next_node     = &list->nodes[next_position];

    FREE(del_node->value);
    del_node->prev = kNIL;

    del_node->next = list->free_head;
    list->free_head = del_position;
    
    prev_node->next = next_position;
    next_node->prev = prev_position;

    --list->size;

    // ListReallocDown(list, NONE_CAPACITY); // FIXME - 2:4

    return LIST_OK;
}

InMemoryListErr InMemoryListLinearization(InMemoryList* list, size_t new_capacity) {
    assert( list != NULL );

    if (new_capacity < list->size) {
        return LIST_WRONG_CAPACITY;
    }

    Node* new_nodes = (Node*)calloc(new_capacity, sizeof(Node));
    if (new_nodes == NULL) {
        return LIST_CALLOC_FAILED;
    }

    new_nodes[kDummyElemIdx].next = (list->size > 1) ? 1 : kDummyElemIdx;
    new_nodes[kDummyElemIdx].prev =  list->size - 1;

    for (size_t node = RealBegin(list), new_node = 1; node != kDummyElemIdx; 
                                        node = RealNext(list, node), new_node++) {
        new_nodes[new_node].value = list->nodes[node].value;
        new_nodes[new_node].next  = new_node + 1;
        new_nodes[new_node].prev  = new_node - 1;
    }

    new_nodes[list->size - 1].next = kDummyElemIdx;

    free(list->nodes);
    list->capacity = new_capacity;
    list->nodes = new_nodes;

    return LIST_OK;
}

static size_t RealBegin(InMemoryList* list) {
    assert( list != NULL );

    return list->nodes[kDummyElemIdx].next;
}

static size_t RealEnd(InMemoryList* list) {
    assert( list != NULL );

    return list->nodes[kDummyElemIdx].prev;
}

static size_t RealNext(InMemoryList* list, size_t node) {
    assert( list != NULL );

    return list->nodes[node].next;
}