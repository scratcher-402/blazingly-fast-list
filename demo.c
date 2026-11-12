#include <stdio.h>

#define SPDEBUG_IMPLEMENTATION
#include "spdebug.h"

#define SP_LIST_IMPLEMENTATION
#define SP_LIST_PRINTF_SPEC "%d"
typedef int ListElement_t;
#include "list.h"

static inline void handle_list_error(ListError err) {
    if (err) {
        $err("List error: %s", list_error_messages[err]);
    }
}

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

/* Operations */
void op_insert_to_beginning(List* list) {
    ListError err = LIST_OK;
    size_t index = LIST_NULL_INDEX;
    int value = 0;

    printf("Value: ");
    int count = scanf("%d", &value);
    if (count != 1) {
        $err("Input error");
        return;
    }

    err = list_insert(list, &index, value);
    handle_list_error(err);
}

void op_insert_to_end(List* list) {
    ListError err = LIST_OK;
    size_t index = list->tail;
    int value = 0;

    printf("Value: ");
    int count = scanf("%d", &value);
    if (count != 1) {
        $err("Input error");
        return;
    }

    err = list_insert(list, &index, value);
    handle_list_error(err);
}

void op_insert_by_index(List* list) {
    ListError err = LIST_OK;
    size_t index = 0;
    int value = 0;

    printf("Index: ");
    int count = scanf("%zu", &index);
    if (count != 1) {
        $err("Input error");
        return;
    }

    printf("Value: ");
    count = scanf("%d", &value);
    if (count != 1) {
        $err("Input error");
        return;
    }

    err = list_insert(list, &index, value);
    handle_list_error(err);
}

void op_find(List* list) {
    ListError err = LIST_OK;
    size_t index = LIST_NULL_INDEX;
    int value = 0;

    printf("Value: ");
    int count = scanf("%d", &value);
    if (count != 1) {
        $err("Input error");
        return;
    }

    err = list_find(list, &index, value);
    if (err) {
        handle_list_error(err);
        puts("Could not find element");
    } else {
        printf("Element index: %zu\n", index);
    }
}

void op_delete(List* list) {
    ListError err = LIST_OK;
    size_t index = 0;

    printf("Index: ");
    int count = scanf("%zu", &index);
    if (count != 1) {
        $err("Input error");
        return;
    }

    err = list_delete(list, index);
    handle_list_error(err);
}

void op_graph_dump(List* list) {
    FILE* dot_file = fopen("list_dump.dot", "w");
    $errno;
    if (!dot_file) {
        $err("Could not open file to write dump");
        return;
    }

    list_dot_dump(list, dot_file);

    fclose(dot_file);
}

void (*operations[])(List* list) = {
        op_insert_to_beginning,
        op_insert_to_end,
        op_insert_by_index,
        op_find,
        op_delete,
        op_graph_dump,
};

const size_t operations_count = sizeof(operations) / sizeof(void (*)(List* list));

int main() {
    debug_config.log_file_path = "list_demo.log";
    $init;

    List* list = NULL;
    ListError err = list_new(&list, 15);

    size_t index = LIST_NULL_INDEX;
    for (int i = 0; i < 10; i++) {
        list_insert(list, &index, i * 5);
    }

    while (1) {
        // print_list(list);

        list_verify(list);

        puts("1. Insert to the beginning\n"
             "2. Insert to the end\n"
             "3. Insert to specified index\n"
             "4. Find index of element\n"
             "5. Delete element by index\n"
             "6. List graph dump\n"
             "0. Exit"
        );

        size_t choice = 0;
        int count = scanf("%zu", &choice);
        if (count != 1) {
            $fatal("Invalid input");
            break;
        }

        if (choice > operations_count) {
            $err("Invalid choice: %zu", choice);
        } else {
            $info("Your choice: %zu", choice);

            if (choice == 0) break;

            operations[choice - 1](list);
        }
    }

    list_free(&list);

    return 0;
}
