#include <stdlib.h>
#include <string.h>

#include "in_memory_list_internal.h"

static const size_t kInitCapacity = 8;
static const unsigned int kExpMul = 2;

static const size_t kIMListEnd = kDummyElemIdx;

static void InitFreeNodes(IMList* list, size_t first, size_t next) {
    assert(first > 0 && first <= list->capacity + 1);

    for (size_t node = first; node <= list->capacity; ++node) {
        list->nodes[node] = (IMListNode){
            .next = node == list->capacity ? next : node + 1,
            .prev = IMLIST_NIL
        };
    }

    list->free_head = first <= list->capacity ? first : next;
}

IMList* IMListCreate(size_t capacity, size_t element_size) {
    if (element_size == 0 || capacity > MaxCapacity(element_size)) {
        return NULL;
    }

    IMList* list = malloc(sizeof(*list));
    if (list == NULL) {
        return NULL;
    }

    IMListNode* nodes = malloc((capacity + 1) * sizeof(*nodes));
    if (nodes == NULL) {
        free(list);
        return NULL;
    }

    unsigned char* values = capacity == 0 ? NULL : malloc(capacity * element_size);
    if (capacity != 0 && values == NULL) {
        free(nodes);
        free(list);
        return NULL;
    }

    *list = (IMList){
        .nodes = nodes,
        .values = values,
        .capacity = capacity,
        .element_size = element_size,
        .is_linearized = true
    };

    nodes[kDummyElemIdx] = (IMListNode){0};

    InitFreeNodes(list, 1, IMLIST_NIL);

    return list;
}

void IMListDestroy(IMList* list) {
    if (list != NULL) {
        free(list->values);
        free(list->nodes);
        free(list);
    }
}

void IMListClear(IMList* list) {
    if (list == NULL) {
        return;
    }

    list->size = 0;
    list->is_linearized = true;
    list->nodes[kDummyElemIdx] = (IMListNode){0};
    InitFreeNodes(list, 1, IMLIST_NIL);
}

size_t IMListSize(const IMList* list) {
    return list == NULL ? 0 : list->size;
}

size_t IMListCapacity(const IMList* list) {
    return list == NULL ? 0 : list->capacity;
}

IMListErr IMListReserve(IMList* list, size_t capacity) {
    if (list == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    if (capacity <= list->capacity) {
        return IMLIST_OK;
    }

    if (capacity > MaxCapacity(list->element_size)) {
        return IMLIST_SIZE_OVERFLOW;
    }

    IMListNode* nodes = malloc((capacity + 1) * sizeof(*nodes));
    if (nodes == NULL) {
        return IMLIST_ALLOC_FAILED;
    }

    unsigned char* values = realloc(list->values, capacity * list->element_size);
    if (values == NULL) {
        free(nodes);
        return IMLIST_ALLOC_FAILED;
    }

    size_t first = list->capacity + 1;
    memcpy(nodes, list->nodes, first * sizeof(*nodes));
    free(list->nodes);

    list->nodes = nodes;
    list->values = values;
    list->capacity = capacity;

    if (list->is_linearized) {
        InitFreeNodes(list, list->size + 1, IMLIST_NIL);
    } else {
        InitFreeNodes(list, first, list->free_head);
    }

    return IMLIST_OK;
}

static IMListErr Grow(IMList* list) {
    size_t capacity = list->capacity;
    size_t maximum  = MaxCapacity(list->element_size);

    if (capacity == maximum) {
        return IMLIST_SIZE_OVERFLOW;
    }

    size_t target = capacity == 0 ? kInitCapacity :
                    capacity > maximum / kExpMul ? maximum : capacity * kExpMul;
    if (target > maximum) {
        target = maximum;
    }

    return IMListReserve(list, target);
}

IMListIter IMListBegin(const IMList* list) {
    return list == NULL ? kIMListEnd : RealBegin(list);
}

IMListIter IMListBack(const IMList* list) {
    return list == NULL ? kIMListEnd : RealBack(list);
}

bool IMListIterValid(const IMList* list, IMListIter iter) {
    return list != NULL && iter != kIMListEnd && iter <= list->capacity &&
           list->nodes[iter].prev != IMLIST_NIL;
}

IMListIter IMListNext(const IMList* list, IMListIter iter) {
    return IMListIterValid(list, iter) ? RealNext(list, iter) : kIMListEnd;
}

IMListIter IMListPrev(const IMList* list, IMListIter iter) {
    if (iter == kIMListEnd) {
        return IMListBack(list);
    }

    return IMListIterValid(list, iter) ? RealPrev(list, iter) : kIMListEnd;
}

void* IMListValue(IMList* list, IMListIter iter) {
    return IMListIterValid(list, iter) ? RealValue(list, iter) : NULL;
}

const void* IMListConstValue(const IMList* list, IMListIter iter) {
    return IMListIterValid(list, iter) ? RealValue(list, iter) : NULL;
}

IMListIter IMListAt(const IMList* list, size_t position) {
    if (list == NULL || position >= list->size) {
        return kIMListEnd;
    }

    if (list->is_linearized) {
        return position + 1;
    }

    if (position <= (list->size - 1) / 2) {
        size_t node = RealBegin(list);
        for (size_t index = 0; index < position; ++index) {
            node = RealNext(list, node);
        }

        return node;
    }

    size_t node = RealBack(list);
    for (size_t index = list->size - 1; index > position; --index) {
        node = RealPrev(list, node);
    }

    return node;
}

static IMListErr InsertAfter(IMList* list, size_t previous,
                             const void* value, IMListIter* inserted) {
    void* copy = NULL;
    if (list->size == list->capacity) {
        if (list->capacity == MaxCapacity(list->element_size)) {
            return IMLIST_SIZE_OVERFLOW;
        }

        copy = malloc(list->element_size);
        if (copy == NULL) {
            return IMLIST_ALLOC_FAILED;
        }

        memcpy(copy, value, list->element_size);

        IMListErr error = Grow(list);
        if (error != IMLIST_OK) {
            free(copy);
            return error;
        }

        value = copy;
    }

    size_t node = list->free_head;
    size_t next = RealNext(list, previous);

    assert(node != IMLIST_NIL && node <= list->capacity);

    memmove(RealValue(list, node), value, list->element_size);
    if (copy != NULL) {
        free(copy);
    }

    list->free_head = list->nodes[node].next;
    list->nodes[node] = (IMListNode){
        .next = next,
        .prev = previous
    };
    list->nodes[previous].next = node;
    list->nodes[next].prev = node;
    list->is_linearized = list->size == 0 ? node == 1 :
                          list->is_linearized && next == kDummyElemIdx
                                              && node == list->size + 1;

    ++list->size;

    if (inserted != NULL) {
        *inserted = node;
    }

    return IMLIST_OK;
}

IMListErr IMListInsertBefore(IMList* list, IMListIter position,
                             const void* value, IMListIter* inserted) {
    if (list == NULL || value == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    if (position != kIMListEnd && !IMListIterValid(list, position)) {
        return IMLIST_INVALID_ITERATOR;
    }

    return InsertAfter(list, RealPrev(list, position), value, inserted);
}

IMListErr IMListInsertAfter(IMList* list, IMListIter position,
                            const void* value, IMListIter* inserted) {
    if (list == NULL || value == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    if (!IMListIterValid(list, position)) {
        return IMLIST_INVALID_ITERATOR;
    }

    return InsertAfter(list, position, value, inserted);
}

IMListErr IMListErase(IMList* list, IMListIter iter, IMListIter* next) {
    if (list == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    if (!IMListIterValid(list, iter)) {
        return IMLIST_INVALID_ITERATOR;
    }

    IMListNode* node = &list->nodes[iter];
    size_t successor = node->next;
    size_t previous  = node->prev;

    list->nodes[previous].next = successor;
    list->nodes[successor].prev = previous;

    *node = (IMListNode){
        .next = list->free_head,
        .prev = IMLIST_NIL
    };

    list->free_head = iter;

    --list->size;

    list->is_linearized = list->size == 0 ||
        (list->is_linearized && successor == kDummyElemIdx);

    if (next != NULL) {
        *next = successor;
    }

    return IMLIST_OK;
}

IMListErr IMListPopBack(IMList* list) {
    if (list == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    return list->size == 0 ? IMLIST_UNDERFLOW : IMListErase(list, RealBack(list), NULL);
}

IMListErr IMListPopFront(IMList* list) {
    if (list == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    return list->size == 0 ? IMLIST_UNDERFLOW : IMListErase(list, RealBegin(list), NULL);
}

static IMListErr Rebuild(IMList* list, size_t capacity) {
    if (capacity < list->size) {
        return IMLIST_INVALID_CAPACITY;
    }

    if (capacity > MaxCapacity(list->element_size)) {
        return IMLIST_SIZE_OVERFLOW;
    }

    IMListNode* nodes = malloc((capacity + 1) * sizeof(*nodes));
    if (nodes == NULL) {
        return IMLIST_ALLOC_FAILED;
    }

    unsigned char* values = capacity == 0 ? NULL :
                            malloc(capacity * list->element_size);
    if (capacity != 0 && values == NULL) {
        free(nodes);
        return IMLIST_ALLOC_FAILED;
    }

    nodes[kDummyElemIdx] = (IMListNode){
        .next = list->size == 0 ? kDummyElemIdx : 1,
        .prev = list->size
    };

    size_t target = 1;
    for (size_t node = RealBegin(list); node != kIMListEnd; node = RealNext(list, node)) {
        memcpy(values + (target - 1) * list->element_size,
               RealValue(list, node), list->element_size);

        nodes[target] = (IMListNode){
            .next = target == list->size ? kDummyElemIdx : target + 1,
            .prev = target - 1
        };

        ++target;
    }

    free(list->nodes);
    free(list->values);

    list->nodes = nodes;
    list->values = values;
    list->capacity = capacity;
    list->is_linearized = true;

    InitFreeNodes(list, list->size + 1, IMLIST_NIL);

    return IMLIST_OK;
}

IMListErr IMListShrinkToFit(IMList* list) {
    if (list == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    return list->capacity == list->size ? IMLIST_OK : Rebuild(list, list->size);
}

IMListErr IMListLinearize(IMList* list) {
    if (list == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    return list->is_linearized ? IMLIST_OK : Rebuild(list, list->capacity);
}

static void MoveNode(IMList* list, size_t source, size_t destination) {
    IMListNode* nodes = list->nodes;

    memcpy(RealValue(list, destination), RealValue(list, source),
           list->element_size);

    nodes[destination] = nodes[source];
    nodes[nodes[destination].prev].next = destination;
    nodes[nodes[destination].next].prev = destination;
    nodes[source] = (IMListNode){
        .next = IMLIST_NIL,
        .prev = IMLIST_NIL
    };
}

IMListErr IMListCompact(IMList* list) {
    if (list == NULL) {
        return IMLIST_INVALID_ARGUMENT;
    }

    if (list->is_linearized) {
        return IMLIST_OK;
    }

    size_t right = list->capacity;
    for (size_t left = 1; left <= list->size; ++left) {
        if (list->nodes[left].prev != IMLIST_NIL) {
            continue;
        }

        while (right > list->size && list->nodes[right].prev == IMLIST_NIL) {
            --right;
        }

        assert(right > list->size);

        MoveNode(list, right, left);
        --right;
    }

    InitFreeNodes(list, list->size + 1, IMLIST_NIL);

    list->is_linearized = true;

    size_t expected = 1;
    for (size_t node = RealBegin(list); node != kIMListEnd; node = RealNext(list, node)) {
        if (node != expected++) {
            list->is_linearized = false;
            break;
        }
    }

    return IMLIST_OK;
}

void IMListForEach(IMList* list, IMListCallback callback, void* context) {
    if (list == NULL || callback == NULL) {
        return;
    }

    for (size_t node = RealBegin(list); node != kIMListEnd; node = RealNext(list, node)) {
        callback(RealValue(list, node), context);
    }
}
