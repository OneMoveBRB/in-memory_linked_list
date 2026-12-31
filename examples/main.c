#include <stdio.h>
#include <stdlib.h>

#include <imlist/imlist.h>
#include <imlist/debug.h>

static void ShowList(IMList* list) {
    for (size_t idx = IMListBegin(list); idx != IMListEnd(list); idx = IMListNext(list, idx)) {
        printf(" [%zu]=%d", idx, *(int*)IMListValue(list, idx));
    }

    printf("\n");
}

int main(int argc, char* argv[]) {
    IMList* list = IMListCtor(0, sizeof(int));
    if (list == NULL) {
        return EXIT_FAILURE;
    }

    for (int i = 0; i < 5; i++) {
        if (IMListPushBack(list, &i) != IMLIST_OK) {
            IMListDtor(list);
            return EXIT_FAILURE;
        }
    }

    int status = EXIT_FAILURE;
    if (IMListErase(list, 1, NULL) != IMLIST_OK) {
        goto cleanup;
    }

    printf("Before           ");
    ShowList(list);

    if (IMListCompact(list) != IMLIST_OK) {
        goto cleanup;
    }

    printf("Compact          ");
    ShowList(list);

    if (argc > 1 && IMListWriteDot(list, argv[1]) != 0) {
        fprintf(stderr, "Cannot write %s\n", argv[1]);
        goto cleanup;
    }

    if (IMListLinearize(list) != IMLIST_OK) {
        goto cleanup;
    }

    printf("RealLinearization");
    ShowList(list);
    status = EXIT_SUCCESS;

cleanup:
    IMListDtor(list);

    return status;
}

#if 0
int main(int argc, char* argv[]){
    IMList* list = IMListCtor(0, sizeof(char));
    if (list == NULL) {
        return EXIT_FAILURE;
    }

    char temp = 'A';
    IMListPushBack(list, &temp);

    temp = 'D';
    IMListPushBack(list, &temp);

    temp = 'C';
    IMListPushBack(list, &temp);
    
    temp = 'B';
    IMListPushBack(list, &temp);
    
    IMListErase(list, 2, NULL);

    IMListWriteDot(list, "memory_layout.dot");

    IMListDtor(list);

    return EXIT_SUCCESS;
}
#endif
