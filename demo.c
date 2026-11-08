#include <stdio.h>

#define SPDEBUG_IMPLEMENTATION
#include "spdebug.h"

#define SP_LIST_IMPLEMENTATION
typedef int ListElement_t;
#include "list.h"

void print_list(List* list) {
    int value = 0;
    size_t index = list->head;
    ListError err = LIST_OK;

    list_dump(list);

    while(err != LIST_END) {
        err = list_get(list, &index, &value);
        if (err == LIST_ERR_EMPTY) {
            printf("<empty list>\n");
            return;
        }

        printf("%d ", value);
        assert(!err || err == LIST_END);
    }
    putchar('\n');
}

int main() {
    $init;

    List* list = NULL;
    ListError err = list_new(&list, 67);

    print_list(list);

    size_t index = LIST_NULL_INDEX;
    for (int i = 0; i < 10; i++) {
        list_insert(list, &index, i * 5);
        printf("%d\n", i);
        list_dump(list);
    }

    print_list(list);

    index = LIST_NULL_INDEX;
    for (int i = 0; i < 10; i++) {
        list_insert(list, &index, i * 5);
        printf("%d\n", i);
        list_dump(list);
    }

    print_list(list);

    index = 6;
    list_insert(list, &index, 67);

    print_list(list);

    list_free(&list);

    return 0;
}
