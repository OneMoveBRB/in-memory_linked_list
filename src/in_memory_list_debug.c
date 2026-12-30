#include "in_memory_list_debug.h"

#include <stdio.h>

#include "in_memory_list_internal.h"

bool IMListVerify(const IMList* list) {
    if (list == NULL || list->nodes == NULL || list->element_size == 0 ||
        list->capacity > MaxCapacity(list->element_size) ||
        (list->capacity == 0) != (list->values == NULL) ||
        list->size > list->capacity) {
        return false;
    }

    const IMListNode* nodes = list->nodes;
    if (nodes[kDummyElemIdx].next > list->capacity ||
        nodes[kDummyElemIdx].prev > list->capacity) {
        return false;
    }

    size_t used = 0;
    size_t previous = kDummyElemIdx;
    for (size_t node = nodes[kDummyElemIdx].next; node != kDummyElemIdx; node = nodes[node].next) {
        if (node > list->capacity || used == list->size ||
            nodes[node].prev != previous ||
            nodes[node].next > list->capacity) {
            return false;
        }

        ++used;
        if (list->is_linearized && node != used) {
            return false;
        }

        previous = node;
    }

    if (used != list->size || nodes[kDummyElemIdx].prev != previous) {
        return false;
    }

    size_t free_count = 0;
    for (size_t node = list->free_head; node != IMLIST_NIL; node = nodes[node].next) {
        if (node == kDummyElemIdx || node > list->capacity ||
            free_count == list->capacity - used ||
            nodes[node].prev != IMLIST_NIL) {
            return false;
        }

        ++free_count;
    }

    return free_count == list->capacity - used;
}

static void ShowTarget(FILE* stream, const IMList* list, size_t node) {
    if (node == IMLIST_NIL) {
        fputs("nil", stream);
    } else if (node > list->capacity) {
        fputs("invalid", stream);
    } else {
        fprintf(stream, "node%zu", node);
    }
}

int IMListWriteDot(const IMList* list, const char* file_name) {
    if (list == NULL || list->nodes == NULL || file_name == NULL) {
        return -1;
    }

    FILE* stream = fopen(file_name, "w");
    if (stream == NULL) {
        return -1;
    }

    fprintf(stream, "digraph List {\n  rankdir=LR;\n"
        "  node [shape=record, style=filled];\n"
        "  nil [label=\"NIL\", fillcolor=lightgray];\n"
        "  invalid [label=\"INVALID\", fillcolor=red];\n"
        "  label=\"size=%zu, capacity=%zu, linearized=%s\";\n",
        list->size, list->capacity, list->is_linearized ? "true" : "false");

    for (size_t node = 0; node <= list->capacity; ++node) {
        const IMListNode* current = &list->nodes[node];
        if (node == kDummyElemIdx) {
            fputs("  node0 [label=\"END / dummy\", fillcolor=gold];\n", stream);
        } else if (current->prev == IMLIST_NIL) {
            fprintf(stream, "  node%zu [label=\"%zu | free\", fillcolor=pink];\n", node, node);
        } else {
            fprintf(stream, "  node%zu [label=\"%zu | value: %p\", fillcolor=lightblue];\n",
                    node, node, (void*)RealValue(list, node));
        }

        fprintf(stream, "  node%zu -> ", node);
        ShowTarget(stream, list, current->next);

        if (current->prev == IMLIST_NIL && node != kDummyElemIdx) {
            fputs(" [color=purple];\n", stream);
        } else {
            fprintf(stream, " [label=\"next\", color=seagreen];\n  node%zu -> ", node);
            ShowTarget(stream, list, current->prev);
            fputs(" [label=\"prev\", color=steelblue, constraint=false];\n", stream);
        }
    }

    fputs("  head [shape=plaintext];\n  head -> ", stream);
    ShowTarget(stream, list, RealBegin(list));

    fputs(";\n  tail [shape=plaintext];\n  tail -> ", stream);
    ShowTarget(stream, list, RealBack(list));

    fputs(";\n  free_head [shape=plaintext];\n  free_head -> ", stream);
    ShowTarget(stream, list, list->free_head);

    fputs(";\n}\n", stream);

    int failed = ferror(stream);
    return fclose(stream) == 0 && !failed ? 0 : -1;
}
