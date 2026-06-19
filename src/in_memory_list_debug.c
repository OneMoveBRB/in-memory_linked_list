#include "../include/in_memory_list_debug.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>

#include "../include/in_memory_list.h"
#include "../include/in_memory_list_private.h"

static const unsigned int kDummyElemIdx = 0;

static bool IsValidNodePtr(IMList* list, size_t node);
static void ShowValidArrow(FILE* fp, IMList* list, size_t node_from, size_t node_to, bool is_next);

void DotVizualizeList(IMList* list, const char* file_name) {
    assert( list != NULL );
    assert( file_name != NULL );

    FILE* fp = fopen(file_name, "w");
    if (fp == NULL) {
        return; // FIXME
    }

    fprintf(fp, "digraph List {\n\t"
                "rankdir=LR;\n\t"
                "node [shape=record, style=filled, fillcolor=lightblue];\n\t"
                "edge [fontsize=10,  color=black];\n\n\t");

    // ------------------------- Node Initialization -------------------------

    for (size_t node = 0; node < list->capacity; node++) {
        if (list->nodes[node].prev == NIL) {
            fprintf(fp, "node%zu [label=\"<f0> value: %p | <f1> Ridx: %zu | Uidx: %zu | {<f2>  Rprev: NIL | <f3> Rnext: %zu}\", fillcolor=pink];\n\t",
                    node, list->nodes[node].value, node, node-1, list->nodes[node].next);
        } else {
            fprintf(fp, "node%zu [label=\"<f0> value: %p | <f1> Ridx: %zu | Uidx: %zu | {<f2>  Rprev: %zu | <f3> Rnext: %zu}\"];\n\t",
                    node, list->nodes[node].value, node, node-1, list->nodes[node].prev, list->nodes[node].next);
        }
    } fprintf(fp, "\n\t");

    fprintf(fp, "nodeNIL [label=\"NIL\", shape=hexagon, fillcolor=red];\n\t"); //TODO
    fprintf(fp, "nodeInvalidPtr [label=\"INVALID PTR\", shape=hexagon, fillcolor=red];\n\t"); //TODO

    for (size_t node = 0; node < list->capacity - 1; node++) {
        fprintf(fp, "node%zu:f3 -> node%zu:f2 [color=white]\n\t", node, node + 1);
    }

    // ------------------------- Drawing Arrows -------------------------

    unsigned char* visited_nodes = (unsigned char*)calloc(list->capacity, sizeof(unsigned char));
    if (visited_nodes == NULL) {
        fprintf(stderr, "visited_nodes == NULL\n");
        return; //FIXME
    } // 0 - not processed, 1 - prev processed, 2 - right processed, 3 - both processed

    for (size_t node = 0; node < list->capacity; node++) {
        if (list->nodes[node].prev == NIL) {
            fprintf(fp, "node%zu:f2 -> nodeNIL [color=red, arrowhead=normal];\n\t", node);
        
        } else if (IsValidNodePtr(list, list->nodes[node].prev) == false) {
            fprintf(stderr, "Invailed node ptr: nodes[%zu].prev -> %zu\n", node, list->nodes[node].prev);
            fprintf(fp, "node%zu:f2 -> nodeInvalidPtr [color=red, arrowhead=normal];\n\t", node);
        
        } else if (visited_nodes[node] != 1 && visited_nodes[node] != 3){
            ShowValidArrow(fp, list, node, list->nodes[node].prev, false);
            visited_nodes[list->nodes[node].prev] |= 2;
        }

        if (list->nodes[node].next == NIL) {
            fprintf(fp, "node%zu:f3 -> nodeNIL [color=red, arrowhead=normal];\n\t", node);
        
        } else if (IsValidNodePtr(list, list->nodes[node].next) == false) {
            fprintf(stderr, "Invailed node ptr: nodes[%zu].next -> %zu\n", node, list->nodes[node].next);
            fprintf(fp, "node%zu:f3 -> nodeInvalidPtr [color=red, arrowhead=normal];\n\t", node);
        
        } else if (visited_nodes[node] != 2 && visited_nodes[node] != 3){
            ShowValidArrow(fp, list, node, list->nodes[node].next, true);
            visited_nodes[list->nodes[node].next] |= 1;
        }
    }

    free(visited_nodes);

    fprintf(fp, "head [shape=plaintext, label=\"HEAD\"];\n\t"
                "head -> node%zu [color=orange, style=bold];\n\t"
                "tail [shape=plaintext, label=\"TAIL\"];\n\t"
                "tail -> node%zu:f0 [color=orange, style=bold];\n\t"
                "free [shape=plaintext, label=\"FREE\"];\n\t"
                "free -> node%zu [color=purple, style=bold];\n",
                IMListFront(list) + 1, IMListEnd(list) + 1, list->free_head);

    fprintf(fp, "}");
    fclose(fp);
}

static bool IsValidNodePtr(IMList* list, size_t node) {
    assert( list != NULL );

    return (node < list->capacity);
}

static void ShowValidArrow(FILE* fp, IMList* list, size_t node_from, size_t node_to, bool is_next) {
    assert( fp   != NULL );
    assert( list != NULL );

    if (is_next) {
        if (node_from == list->nodes[node_to].prev) {
            fprintf(fp, "node%zu:f3 -> node%zu:f2 [color=green, dir=both, arrowhead=normal];\n\t",
                        node_from, node_to);
        } else {
            fprintf(fp, "node%zu:f3 -> node%zu:f2 [color=blue, arrowhead=normal];\n\t",
                        node_from, node_to);
        }
    } else {
        if (node_from == list->nodes[node_to].next) {
            fprintf(fp, "node%zu:f2 -> node%zu:f3 [color=green, dir=both, arrowhead=normal];\n\t",
                        node_from, node_to);
        } else {
            fprintf(fp, "node%zu:f2 -> node%zu:f3 [color=blue, arrowhead=normal];\n\t",
                        node_from, node_to);
        }
    }
}
