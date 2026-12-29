#include "in_memory_list_private.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

static const size_t kShrMul = 4;

static void RemoveNodeAt(IMList* list, size_t idx);
static void InsertNodeAfter(IMList* list, size_t idx, void* value);

void InitFreeNodes(IMList* list, size_t first, size_t next) {
    assert( list != NULL );
    assert( first > 0 && first <= list->capacity );

    for (size_t node = first; node < list->capacity; node++) {
        list->nodes[node].value = NULL;
        list->nodes[node].prev  = NIL;
        list->nodes[node].next  = node + 1;
    }

    if (first < list->capacity) {
        list->nodes[list->capacity - 1].next = next;
        list->free_head = first;
    } else {
        list->free_head = next;
    }
}

IMListErr RealInsertAfter(IMList* list, size_t idx, void* value) {
    assert( list != NULL );

    if (idx >= list->capacity || list->nodes[idx].prev == NIL) {
        return LIST_INVALID_NODE;
    }

    void* copy = NULL;
    if (value != NULL) {
        copy = calloc(1, list->element_size);
        if (copy == NULL) {
            return LIST_CALLOC_FAILED;
        }

        memcpy(copy, value, list->element_size);
    }

    if (list->size == list->capacity) {
        IMListErr err = IMListReallocUp(list);
        if (err != LIST_OK) {
            free(copy);
            return err;
        }
    }

    InsertNodeAfter(list, idx, copy);
    ++list->size;

    return LIST_OK;
}

static void InsertNodeAfter(IMList* list, size_t idx, void* value) {
    assert( list != NULL );
    assert( list->free_head < list->capacity );

    size_t prev_position = idx;
    Node*  prev_node     = &list->nodes[prev_position];

    size_t next_position = prev_node->next;
    Node*  next_node     = &list->nodes[next_position];

    size_t free_position = list->free_head;
    Node*  free_node     = &list->nodes[free_position];

    list->free_head  = free_node->next;
    free_node->value = value;

    prev_node->next = free_position;
    free_node->prev = prev_position;

    next_node->prev = free_position;
    free_node->next = next_position;
}

IMListErr RealDeleteAt(IMList* list, size_t idx) {
    assert( list != NULL );

    if (list->size == 1) {
        return LIST_UNDERFLOW;
    }

    if (idx == kDummyElemIdx || idx >= list->capacity || list->nodes[idx].prev == NIL) {
        return LIST_INVALID_NODE;
    }

    RemoveNodeAt(list, idx);
    --list->size;

    size_t capacity = IMListGetCapacity(list);
    if (capacity / kExpMul >= kInitCapacity && IMListGetSize(list) <= capacity / kShrMul) {
        (void)IMListReallocDown(list);
    }

    return LIST_OK;
}

static void RemoveNodeAt(IMList* list, size_t idx) {
    assert( list != NULL );

    Node*  del_node      = &list->nodes[idx];
    size_t prev_position = del_node->prev;
    size_t next_position = del_node->next;

    list->nodes[prev_position].next = next_position;
    list->nodes[next_position].prev = prev_position;

    free(del_node->value);
    del_node->value = NULL;
    del_node->prev  = NIL;
    del_node->next  = list->free_head;
    list->free_head = idx;
}

IMListErr Linearization(IMList* list, size_t new_capacity) {
    assert( list != NULL );

    size_t list_size = list->size;
    if (new_capacity < list_size) {
        return LIST_WRONG_CAPACITY;
    }

    Node* new_nodes = (Node*)calloc(new_capacity, sizeof(Node));
    if (new_nodes == NULL) {
        return LIST_CALLOC_FAILED;
    }

    new_nodes[kDummyElemIdx].value = NULL;
    new_nodes[kDummyElemIdx].next  = (list_size > 1) ? 1 : kDummyElemIdx;
    new_nodes[kDummyElemIdx].prev  = list_size - 1;

    size_t new_node = 1;
    for (size_t node = RealBegin(list); node != kDummyElemIdx; node = RealNext(list, node)) {
        new_nodes[new_node].value = list->nodes[node].value;
        new_nodes[new_node].next  = new_node + 1;
        new_nodes[new_node].prev  = new_node - 1;
        ++new_node;
    }

    new_nodes[list_size - 1].next = kDummyElemIdx;

    free(list->nodes);
    list->capacity = new_capacity;
    list->nodes    = new_nodes;
    InitFreeNodes(list, list_size, NIL);

    return LIST_OK;
}

IMListErr GroupNodes(IMList* list) {
    assert( list != NULL );

    Node*  list_nodes = list->nodes;
    size_t right      = list->capacity - 1;

    for (size_t left = 1; left < list->size; left++) {
        if (list_nodes[left].prev != NIL) {
            continue;
        }

        while (right >= list->size && list_nodes[right].prev == NIL) {
            --right;
        }

        assert( right >= list->size );

        list_nodes[left] = list_nodes[right];
        list_nodes[list_nodes[left].prev].next = left;
        list_nodes[list_nodes[left].next].prev = left;
        --right;
    }

    InitFreeNodes(list, list->size, NIL);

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
    assert( idx < list->capacity );

    return list->nodes[idx].next;
}
