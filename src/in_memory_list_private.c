#include "../include/in_memory_list_private.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "../include/in_memory_list.h"

#define FREE(ptr)               \
    do {                        \
        free(ptr);              \
        ptr = NULL;             \
    } while (0);

static const unsigned int kDummyElemIdx = 0;
static const unsigned int kShrMul       = 4;

static void RemoveNodeAt(IMList* list, size_t idx);
static void InsertNodeAfter(IMList* list, size_t idx, void* value);

IMListErr RealInsertAfter(IMList* list, size_t idx, void* value) {
    assert( list != NULL );

    if (list->size == list->capacity) {
        if (IMListReallocUp(list) == LIST_REALLOC_FAILED) {
            return LIST_OVERFLOW;
        }
    }

    if (list->nodes[idx].prev == NIL) {
        return LIST_INVALID_NODE;
    }

    InsertNodeAfter(list, idx, value);

    ++list->size;

    return LIST_OK;
}

static void InsertNodeAfter(IMList* list, size_t idx, void* value) {
    assert( list != NULL );

    size_t prev_position = idx;
    Node*  prev_node     = &list->nodes[prev_position];

    size_t next_position = prev_node->next;
    Node*  next_node     = &list->nodes[next_position];

    size_t free_position = list->free_head;
    Node*  free_node     = &list->nodes[free_position];

    list->free_head = free_node->next;

    if (value != NULL) {
        free_node->value = calloc(1, list->element_size);
        memcpy(free_node->value, value, list->element_size);
    } else {
        free_node->value = NULL;
    }

    prev_node->next = free_position;
    free_node->prev = prev_position;

    next_node->prev = free_position;
    free_node->next = next_position;
}

IMListErr RealDeleteAt(IMList* list, size_t idx) {
    assert( list != NULL );

    if (list->size == 0) {
        return LIST_UNDERFLOW;
    }

    if (list->nodes[idx].prev == NIL) {
        return LIST_INVALID_NODE;
    }

    RemoveNodeAt(list, idx);

    --list->size;

    if (list->size <= list->capacity / kShrMul) {
        if (IMListReallocDown(list) == LIST_REALLOC_FAILED) {
            return LIST_REALLOC_FAILED;
        }
    }

    return LIST_OK;
}

static void RemoveNodeAt(IMList* list, size_t idx) {
    assert( list != NULL );

    size_t del_position = idx;
    Node*  del_node     = &list->nodes[del_position];
    
    size_t prev_position = del_node->prev;
    Node*  prev_node     = &list->nodes[prev_position];
    
    size_t next_position = del_node->next;
    Node*  next_node     = &list->nodes[next_position];

    FREE(del_node->value);
    del_node->prev = NIL;

    del_node->next = list->free_head;
    list->free_head = del_position;
    
    prev_node->next = next_position;
    next_node->prev = prev_position;
}

IMListErr RealLinearization(IMList* list, size_t new_capacity) {
    assert( list != NULL );

    size_t list_size = list->size;

    if (new_capacity < list_size) {
        return LIST_WRONG_CAPACITY;
    }

    Node* new_nodes = (Node*)calloc(new_capacity, sizeof(Node));
    if (new_nodes == NULL) {
        return LIST_CALLOC_FAILED;
    }

    new_nodes[kDummyElemIdx].next = (list_size > 1) ? 1 : kDummyElemIdx;
    new_nodes[kDummyElemIdx].prev =  list_size - 1;

    for (size_t node = RealBegin(list), new_node = 1; node != kDummyElemIdx; 
                                        node = RealNext(list, node), new_node++) {
        new_nodes[new_node].value = list->nodes[node].value;
        new_nodes[new_node].next  = new_node + 1;
        new_nodes[new_node].prev  = new_node - 1;
    }

    new_nodes[list_size - 1].next = kDummyElemIdx;

    for (size_t node = list_size; node < new_capacity - 1; node++) {
        new_nodes[node].value = NULL;
        new_nodes[node].prev  = NIL;
        new_nodes[node].next  = node + 1;
    }

    if (list_size < new_capacity) {
        new_nodes[new_capacity - 1].value = NULL;
        new_nodes[new_capacity - 1].prev  = NIL;
        new_nodes[new_capacity - 1].next  = NIL;

        list->free_head = list_size;
    } else {
        list->free_head = NIL;
    }

    free(list->nodes);
    list->capacity = new_capacity;
    list->nodes = new_nodes;

    return LIST_OK;
}

IMListErr GroupNodes(IMList* list) {
    assert( list != NULL );

    size_t new_free_head = NIL;
    Node*  list_nodes = list->nodes;

    size_t left = 1, right = list->capacity - 1;

    while (left < right && list_nodes[left].prev != NIL) {
        ++left;
    }

    while (left < right && list_nodes[right].prev == NIL) {
        --right;
    }

    size_t new_free_tail = right;

    while (left < right) {
        size_t prev_node = list_nodes[right].prev;
        void* curr_value = list_nodes[right].value;

        list_nodes[right].value = NULL;
        RemoveNodeAt(list, right);

        list->free_head = left;
        list_nodes[left].next = NIL;
        InsertNodeAfter(list, prev_node, NULL);
        list_nodes[left].value = curr_value;

        while (left < right && list_nodes[left].prev != NIL) {
            ++left;
        }

        while (left <= right && list_nodes[right].prev == NIL) {
            list_nodes[right].next = new_free_head;
            new_free_head = right;
            --right;
        }
    }

    if (list->free_head == NIL) {
        list->free_head = new_free_head;
    }

    if (new_free_tail + 1 < list->capacity) {
        list_nodes[new_free_tail].next = new_free_tail + 1;
    }

    return LIST_OK;
}

size_t RealBegin(IMList* list) {
    assert( list != NULL );

    return list->nodes[kDummyElemIdx].next;
}

size_t RealEnd(IMList* list) {
    assert( list != NULL );

    return list->nodes[kDummyElemIdx].prev;
}

size_t RealNext(IMList* list, size_t idx) {
    assert( list != NULL );

    return list->nodes[idx].next;
}
