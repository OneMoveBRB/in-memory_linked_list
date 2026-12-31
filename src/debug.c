#include <imlist/debug.h>

#include <stdio.h>
#include <stdlib.h>

#include "internal.h"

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

static void ShowIndex(FILE* stream, size_t index) {
    if (index == IMLIST_NIL) {
        fputs("NIL", stream);
    } else {
        fprintf(stream, "%zu", index);
    }
}

static void ShowTarget(FILE* stream, const IMList* list, size_t node) {
    if (node == IMLIST_NIL) {
        fputs("nodeNIL", stream);
    } else if (node > list->capacity) {
        fputs("nodeInvalidPtr", stream);
    } else {
        fprintf(stream, "node%zu", node);
    }
}

static size_t* MakeLogicalIndices(const IMList* list) {
    size_t* indices = malloc((list->capacity + 1) * sizeof(*indices));
    if (indices == NULL) {
        return NULL;
    }

    for (size_t node = 0; node <= list->capacity; ++node) {
        indices[node] = IMLIST_NIL;
    }

    size_t index = 0;
    for (size_t node = RealBegin(list);
         node != kDummyElemIdx && node <= list->capacity &&
         list->nodes[node].prev != IMLIST_NIL && indices[node] == IMLIST_NIL;
         node = RealNext(list, node)) {
        indices[node] = index++;
    }

    return indices;
}

static void ShowNode(FILE* stream, const IMList* list, size_t node,
                     size_t logical_index) {
    const IMListNode* current = &list->nodes[node];
    bool is_free = current->prev == IMLIST_NIL;
    void* value = node == kDummyElemIdx || is_free ?
                  NULL : RealValue(list, node);

    fprintf(stream, "node%zu [label=\"<f0> value: %p | <f1> Ridx: %zu | Lidx: ",
            node, value, node);
    ShowIndex(stream, logical_index);

    fputs(" | {<f2>  Rprev: ", stream);
    ShowIndex(stream, current->prev);

    fputs(" | <f3> Rnext: ", stream);
    ShowIndex(stream, current->next);

    fprintf(stream, "}\"%s];\n\t", is_free ? ", fillcolor=pink" : "");
}

static void ShowArrow(FILE* stream, const IMList* list, size_t node,
                      size_t target, bool is_next) {
    size_t source_port = is_next ? 3 : 2;
    size_t target_port = is_next ? 2 : 3;

    if (target > list->capacity) {
        fprintf(stream, "node%zu:f%zu -> ", node, source_port);
        ShowTarget(stream, list, target);
        fputs(" [color=red, arrowhead=normal];\n\t", stream);
        return;
    }

    const IMListNode* adjacent = &list->nodes[target];
    bool is_linked = node == (is_next ? adjacent->prev : adjacent->next);

    if (!is_next && is_linked) {
        return;
    }

    fprintf(stream, "node%zu:f%zu -> node%zu:f%zu [color=%s%s, "
                    "arrowhead=normal, constraint=false];\n\t",
            node, source_port, target, target_port,
            is_linked ? "green" : "blue", is_linked ? ", dir=both" : "");
}

int IMListWriteDot(const IMList* list, const char* file_name) {
    if (list == NULL || list->nodes == NULL || file_name == NULL ||
        list->element_size == 0 || list->capacity > MaxCapacity(list->element_size) ||
        (list->capacity != 0 && list->values == NULL)) {
        return -1;
    }

    size_t* indices = MakeLogicalIndices(list);
    if (indices == NULL) {
        return -1;
    }

    FILE* stream = fopen(file_name, "w");
    if (stream == NULL) {
        free(indices);
        return -1;
    }

    fprintf(stream, "digraph List {\n\t"
                    "rankdir=LR;\n\t"
                    "node [shape=record, style=filled, fillcolor=lightblue];\n\t"
                    "edge [fontsize=10, color=black];\n\n\t");

    for (size_t node = 0; node <= list->capacity; ++node) {
        ShowNode(stream, list, node, indices[node]);
    }

    free(indices);

    fputs("\n\tnodeNIL [label=\"NIL\", shape=hexagon, fillcolor=red];\n\t"
          "nodeInvalidPtr [label=\"INVALID PTR\", shape=hexagon, fillcolor=red];\n\n\t",
          stream);

    for (size_t node = 0; node < list->capacity; ++node) {
        fprintf(stream, "node%zu:f3 -> node%zu:f2 [style=invis, weight=100];\n\t",
                node, node + 1);
    }

    fputs("\n\t", stream);

    for (size_t node = 0; node <= list->capacity; ++node) {
        ShowArrow(stream, list, node, list->nodes[node].prev, false);
        ShowArrow(stream, list, node, list->nodes[node].next, true);
    }

    fputs("\n\thead [shape=plaintext, label=\"HEAD\"];\n\t"
          "head -> ", stream);
    ShowTarget(stream, list, RealBegin(list));
    fputs(" [color=orange, style=bold];\n\t"
          "tail [shape=plaintext, label=\"TAIL\"];\n\t"
          "tail -> ", stream);
    size_t tail = RealBack(list);
    ShowTarget(stream, list, tail);
    if (tail <= list->capacity) {
        fputs(":f0", stream);
    }

    fputs(" [color=orange, style=bold];\n\t"
          "free [shape=plaintext, label=\"FREE\"];\n\t"
          "free -> ", stream);
    ShowTarget(stream, list, list->free_head);
    fputs(" [color=purple, style=bold];\n}\n", stream);

    int failed = ferror(stream);
    return fclose(stream) == 0 && !failed ? 0 : -1;
}
