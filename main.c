#include <stdio.h>

#include "include/in_memory_list.h"
#include "include/in_memory_list_debug.h"
#include "include/in_memory_list_private.h"

int main() {
    IMList* list = IMListCtr(0, sizeof(int));

    for (int i = 0; i < 5; i++) {
        IMListLogicPushBack(list, &i);
    }

    // int x = 9;
    // IMListPushFront(list, &x);

    IMListLogicPopBack(list);
    IMListLogicPopFront(list);

    DotVizualizeList(list, "dump/output.txt");

    list = IMListDtr(list);

    return 0;
}