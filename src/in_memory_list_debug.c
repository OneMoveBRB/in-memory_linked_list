#include "in_memory_list_debug.h"

#include <assert.h>
#include <stdio.h>

#include "in_memory_list_private.h"

static void ShowTarget(FILE* fp, IMList* list, size_t node);
static void ShowNode(FILE* fp, IMList* list, size_t node);

int IMListWriteDot(IMList* list, const char* file_name) {
    if (list == NULL || file_name == NULL) {
        return -1;
    }

    FILE* fp = fopen(file_name, "w");
    if (fp == NULL) {
        return -1;
    }

    fprintf(fp, "digraph List {\n"
                "    rankdir=LR;\n"
                "    node [shape=record, style=filled, fillcolor=lightblue];\n"
                "    edge [fontsize=10];\n"
                "    nodeNIL [label=\"NIL\", shape=hexagon, fillcolor=lightgray];\n");

    for (size_t node = 0; node < list->capacity; node++) {
        ShowNode(fp, list, node);
    }

    fprintf(fp, "    head [shape=plaintext, label=\"HEAD\"];\n    head -> ");
    ShowTarget(fp, list, RealBegin(list));
    fprintf(fp, " [color=orange];\n    tail [shape=plaintext, label=\"TAIL\"];\n    tail -> ");
    ShowTarget(fp, list, RealEnd(list));
    fprintf(fp, " [color=orange];\n    free [shape=plaintext, label=\"FREE\"];\n    free -> ");
    ShowTarget(fp, list, list->free_head);
    fprintf(fp, " [color=purple];\n}\n");

    int failed = ferror(fp);

    return (fclose(fp) == 0 && !failed) ? 0 : -1;
}

void DotVizualizeList(IMList* list, const char* file_name) {
    if (IMListWriteDot(list, file_name) != 0) {
        fprintf(stderr, "Failed to write list graph\n");
    }
}

static void ShowTarget(FILE* fp, IMList* list, size_t node) {
    if (node == NIL) {
        fprintf(fp, "nodeNIL");
    } else if (node >= list->capacity) {
        fprintf(fp, "nodeInvalid");
    } else {
        fprintf(fp, "node%zu", node);
    }
}

static void ShowNode(FILE* fp, IMList* list, size_t node) {
    assert( node < list->capacity );

    Node* current = &list->nodes[node];
    if (node == kDummyElemIdx) {
        fprintf(fp, "    node0 [label=\"dummy | Ridx: 0\", fillcolor=gold];\n");
    } else if (current->prev == NIL) {
        fprintf(fp, "    node%zu [label=\"free | Ridx: %zu | Uidx: %zu\", fillcolor=pink];\n",
                node, node, node - 1);
    } else {
        fprintf(fp, "    node%zu [label=\"value: %p | Ridx: %zu | Uidx: %zu\"];\n",
                node, current->value, node, node - 1);
    }

    fprintf(fp, "    node%zu -> ", node);
    ShowTarget(fp, list, current->next);
    if (current->prev == NIL) {
        fprintf(fp, " [color=purple];\n");
        return;
    }

    fprintf(fp, " [label=\"next\", color=seagreen];\n    node%zu -> ", node);
    ShowTarget(fp, list, current->prev);
    fprintf(fp, " [label=\"prev\", color=steelblue, constraint=false];\n");
}
