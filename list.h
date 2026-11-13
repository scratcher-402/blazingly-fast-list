/* SPisok */

#ifdef EDITOR
typedef int ListElement_t;
#define SP_LIST_IMPLEMENTATION
#define SP_LIST_ALWAYS_VERIFY
#endif

#ifndef SPLIST_H
#define SPLIST_H

#include <stddef.h>
#include <stdbool.h>
#include <assert.h>
#include <stdlib.h>

#ifndef SPDEBUG_IMPLEMENTATION
#define SPDEBUG_IMPLEMENTATION
#endif

#include "spdebug.h"

// TODO: add realloc

typedef struct {
    size_t size;
    size_t capacity;
    ListElement_t* data;
    size_t* next;
    size_t* prev;
    size_t next_free;
    size_t head;
    size_t tail;
} List;

typedef enum {
    LIST_OK,
    LIST_ERR_EMPTY,
    LIST_ERR_OVERFLOW,
    LIST_ERR_ALLOC,
    LIST_ERR_INVALID_INDEX,
    LIST_END,
    LIST_ERR_INVALID_ARGUMENT,
} ListError;

#define LIST_NULL_INDEX SIZE_MAX
#define LIST_TERM_INDEX (SIZE_MAX - 1)
#define LIST_MAX_PRE_REALLOC_SIZE (SIZE_MAX / 64)

/* Function prototypes */


ListError list_new(List** list_ptr, size_t size);
ListError list_get(List* list, size_t* index, ListElement_t* value);
ListError list_rget(List* list, size_t* index, ListElement_t* value);
ListError list_insert(List* list, size_t* pos, ListElement_t value);
ListError list_find(List* list, size_t* pos, ListElement_t value);
ListError list_delete(List* list, size_t pos);
void list_dump(List* list);
void list_dot_dump(List* list, FILE* dot_file);
void list_free(List** list_ptr);
void list_verify(List* list);

#endif

#ifdef SP_LIST_IMPLEMENTATION
#ifndef SPLIST_C
#define SPLIST_C

/* Error messages */
const char* list_error_messages[] = {
    "Success",
    "List is empty",
    "List overflow",
    "List allocation error",
    "Invalid index",
    "Reached the end of a list",
    "Invalid argument",
};

/* Functions */

ListError list_new(List** list_ptr, size_t capacity) {
    assert(list_ptr != NULL);

    if (*list_ptr != NULL) $warn("[list_new] Pointer to List structure is not null. You might overwrite an existing list.");

    if (capacity == 0 || capacity >= LIST_TERM_INDEX) {
        $err("[list_new] Invalid capacity: %zu", capacity);
        return LIST_ERR_INVALID_ARGUMENT;
    }

    // Allocate data array
    ListElement_t* data = (ListElement_t*)calloc(capacity, sizeof(ListElement_t));
    if (!data) {
        $err("[list_new] Couldn't allocate memory for list data.");
        return LIST_ERR_ALLOC;
    }

    // Allocate next array
    size_t* next = (size_t*)calloc(capacity, sizeof(size_t));
    if (!next) {
        $err("[list_new] Couldn't allocate memory for next index array.");
        return LIST_ERR_ALLOC;
    }

    // Allocate prev array
    size_t* prev = (size_t*)calloc(capacity, sizeof(size_t));
    if (!prev) {
        $err("[list_new] Couldn't allocate memory for previous index array.");
        return LIST_ERR_ALLOC;
    }

    // Allocate structure
    List* list = (List*)calloc(1, sizeof(List));
    if (!list) {
        $err("[list_new] Couldn't allocate memory for list structure.");
        return LIST_ERR_ALLOC;
    }

    list->size = 0;
    list->capacity = capacity;
    list->data = data;
    list->next = next;
    list->prev = prev;
    list->next_free = 0;

    for (size_t i = 0; i < capacity-1; i++) {
        next[i] = i + 1;
        prev[i] = LIST_NULL_INDEX;
    }

    next[capacity - 1] = LIST_TERM_INDEX;
    prev[capacity - 1] = LIST_NULL_INDEX;

    list->head = LIST_NULL_INDEX;
    list->tail = LIST_NULL_INDEX;

    *list_ptr = list;

    #ifdef SP_LIST_ALWAYS_VERIFY
        list_verify(list);
    #endif

    $debug("[list_new] New list created at %p with capacity %zu", list, capacity);

    return LIST_OK;
}

static inline bool is_unreserved_index(size_t index) {
    return (index != LIST_NULL_INDEX && index != LIST_TERM_INDEX);
}

static inline size_t list_get_next_free(List* list) {
    assert(is_unreserved_index(list->next_free));
    size_t first_free_index = list->next_free;

    list->next_free = list->next[first_free_index];
    return first_free_index;
}

ListError list_get(List* list, size_t* index, ListElement_t* value) {
    assert(list != 0);
    assert(index != NULL);

    #ifdef SP_LIST_ALWAYS_VERIFY
        list_verify(list);
    #endif

    if (list->size == 0) return LIST_ERR_EMPTY;

    if (*index == LIST_NULL_INDEX) {
        assert(list->head != LIST_NULL_INDEX);
        *index = list->head;
        return list_get(list, index, value);
    } else {
        if (*index >= list->capacity) return LIST_ERR_INVALID_INDEX;

        if (value) {
            memcpy(value, &list->data[*index], sizeof(ListElement_t));
        }

        *index = list->next[*index];
        if (*index == LIST_TERM_INDEX) return LIST_END;
        assert(*index != LIST_NULL_INDEX);
        return LIST_OK;
    }
}

ListError list_rget(List* list, size_t* index, ListElement_t* value) {
    assert(list != 0);
    assert(index != NULL);

    #ifdef SP_LIST_ALWAYS_VERIFY
        list_verify(list);
    #endif

    if (list->size == 0) return LIST_ERR_EMPTY;

    if (*index == LIST_NULL_INDEX) {
        assert(list->tail != LIST_NULL_INDEX);
        *index = list->tail;
        return list_rget(list, index, value);
    } else {
        if (*index >= list->capacity) return LIST_ERR_INVALID_INDEX;

        if (value) {
            memcpy(value, &list->data[*index], sizeof(ListElement_t));
        }

        *index = list->prev[*index];
        if (*index == LIST_TERM_INDEX) return LIST_END;
        assert(*index != LIST_NULL_INDEX);
        return LIST_OK;
    }
}

ListError list_find(List* list, size_t* pos, ListElement_t value) {
    assert(list != NULL);
    assert(pos != NULL);

    #ifdef SP_LIST_ALWAYS_VERIFY
        list_verify(list);
    #endif

    *pos = list->head;
    ListElement_t curr_val;
    ListError err = LIST_OK;

    while (err != LIST_END) {
        size_t prev_pos = *pos;
        err = list_get(list, pos, &curr_val);
        if (err && err != LIST_END) return err;

        if (memcmp(&curr_val, &value, sizeof(ListElement_t)) == 0) {
            *pos = prev_pos;
            return LIST_OK;
        }
    }

    return LIST_END;
}

ListError list_realloc(List* list) {
    assert(list != NULL);

    if (list->capacity > LIST_MAX_PRE_REALLOC_SIZE) {
        $err("[list_realloc] Can't reallocate list %p: list capacity is too big (%zu)", list, list->capacity);
        return LIST_ERR_ALLOC;
    } else {
        size_t new_capacity = list->capacity * 2;
        ListElement_t* data_new = (ListElement_t*)reallocarray(list->data, new_capacity, sizeof(ListElement_t));
        if (!data_new) {
            $errno;
            $err("[list_realloc] Couldn't reallocate data array for list %p", list);
            return LIST_ERR_ALLOC;
        }

        size_t* prev_new = (size_t*)reallocarray(list->prev, new_capacity, sizeof(size_t));
        if (!prev_new) {
            $errno;
            $err("[list_realloc] Couldn't reallocate previous element array for list %p", list);
            return LIST_ERR_ALLOC;
        }

        size_t* next_new = (size_t*)reallocarray(list->next, new_capacity, sizeof(size_t));
        if (!next_new) {
            $errno;
            $err("[list_realloc] Couldn't reallocate next element array for list %p", list);
            return LIST_ERR_ALLOC;
        }

        list->data = data_new;
        list->prev = prev_new;
        list->next = next_new;

        list->next[new_capacity - 1] = list->next_free;
        list->prev[new_capacity - 1] = LIST_NULL_INDEX;
        for (size_t i = list->capacity; i < new_capacity - 1; i++) {
            list->next[i] = i+1;
            list->prev[i] = LIST_NULL_INDEX;
        }
        list->next_free = list->capacity;

        list->capacity = new_capacity;

        return LIST_OK;
    }
}

ListError list_insert(List* list, size_t* pos, ListElement_t value) {
    assert(list != NULL);
    assert(pos != NULL);

    #ifdef SP_LIST_ALWAYS_VERIFY
        list_verify(list);
    #endif

    if (list->size == list->capacity) {
        ListError err = list_realloc(list);
        if (err) return err;
    }

    size_t free_pos = list_get_next_free(list);

    list->data[free_pos] = value;

    if (*pos >= list->capacity && *pos != LIST_NULL_INDEX) return LIST_ERR_INVALID_INDEX;

    if (*pos == LIST_NULL_INDEX) {
        // Inserting first element
        if (list->size == 0) {
            list->head = free_pos;
            list->tail = free_pos;
            list->next[free_pos] = LIST_TERM_INDEX;
            list->prev[free_pos] = LIST_TERM_INDEX;
        } else {
            list->next[free_pos] = list->head;
            list->prev[list->head] = free_pos;
            list->prev[free_pos] = LIST_TERM_INDEX;
            list->head = free_pos;
        }
    } else if (list->next[*pos] == LIST_TERM_INDEX) {
        // Inserting to the end
        list->next[list->tail] = free_pos;
        list->prev[free_pos] = list->tail;
        list->tail = free_pos;
        list->next[free_pos] = LIST_TERM_INDEX;
    } else {
        // Inserting to the middle
        list->next[free_pos] = list->next[*pos];
        list->next[*pos] = free_pos;
        list->prev[free_pos] = *pos;
        list->prev[list->next[free_pos]] = free_pos;
    }

    list->size += 1;
    *pos = free_pos;

    return LIST_OK;
}


ListError list_delete(List* list, size_t pos) {
    assert(list != NULL);

    #ifdef SP_LIST_ALWAYS_VERIFY
        list_verify(list);
    #endif

    if (list->size == 0) return LIST_ERR_EMPTY;
    assert(is_unreserved_index(list->head));
    assert(is_unreserved_index(list->tail));

    if (pos == list->head) {
        // Remove first element
        assert(list->prev[pos] == LIST_TERM_INDEX);
        size_t next_pos = list->next[pos];

        if (next_pos == LIST_TERM_INDEX) {
            list->head = LIST_NULL_INDEX;
            list->tail = LIST_NULL_INDEX;
            assert(list->size == 1);
        } else {
            assert(next_pos != LIST_NULL_INDEX);
            list->prev[next_pos] = LIST_TERM_INDEX;
            list->head = next_pos;
        }
    } else if (pos == list->tail) {
        // Remove last element
        assert(list->next[pos] == LIST_TERM_INDEX);
        size_t prev_pos = list->prev[pos];

        assert(is_unreserved_index(prev_pos));

        list->next[prev_pos] = LIST_TERM_INDEX;
        list->tail = prev_pos;
    } else {
        if (pos >= list->capacity) return LIST_ERR_INVALID_INDEX;

        size_t prev_pos = list->prev[pos];
        size_t next_pos = list->next[pos];

        assert(is_unreserved_index(prev_pos));
        assert(is_unreserved_index(next_pos));

        list->next[prev_pos] = next_pos;
        list->prev[next_pos] = prev_pos;
    }

    list->next[pos] = list->next_free;
    list->next_free = pos;
    list->prev[pos] = LIST_NULL_INDEX;
    list->size -= 1;

    return LIST_OK;
}

void list_free(List** list_ptr) {
    assert(list_ptr != NULL);

    #ifdef SP_LIST_ALWAYS_VERIFY
        list_verify(*list_ptr);
    #endif

    if (*list_ptr == NULL) {
        $warn("[list_free] List is already freed");
        return;
    }

    List* list = *list_ptr;

    free(list->data);
    list->data = NULL;
    free(list->next);
    list->next = NULL;
    free(list->prev);
    list->prev = NULL;

    const List* list_saved_ptr = list;

    free(list);
    *list_ptr = NULL;

    $debug("[list_free] List at %p freed", list_saved_ptr);
}

/* Dumping */
#define LIST_COLOR_KEY "\x1b[1;34m"
#define LIST_COLOR_VALUE "\x1b[1;33m"

void list_dump(List* list) {
    assert(list != NULL);

    $debug(LIST_COLOR_KEY "List: " LIST_COLOR_VALUE "%p" COLOR_RESET, list);

    $debug(LIST_COLOR_KEY "Size: " LIST_COLOR_VALUE "%zu" COLOR_RESET, list->size);
    $debug(LIST_COLOR_KEY "Capacity: " LIST_COLOR_VALUE "%zu" COLOR_RESET, list->capacity);
    $debug(LIST_COLOR_KEY "Head: " LIST_COLOR_VALUE "%zu" COLOR_RESET, list->head);
    $debug(LIST_COLOR_KEY "Tail: " LIST_COLOR_VALUE "%zu" COLOR_RESET, list->tail);
}

static const char* colors[] = {
    "black",
    "#006400",
    "#008080",
    "#000080",
    "#4B0082",
    "#8B4513",
    "#8B0000",
    "#556B2F",
};

static const size_t color_count = sizeof(colors) / sizeof(const char*);

void list_dot_dump(List* list, FILE* dot_file) {
    // TODO: mark invalid nodes
    assert(list != NULL);
    assert(dot_file != NULL);
    ListError err = LIST_OK;

    fprintf(dot_file, "digraph List {\n"
    "nodesep=0.5;\n"
    "ranksep=2;\n"
    );

    // Specify order
    fprintf(dot_file, "{");
    for (size_t i = 0; i < list->capacity - 1; i++) {
        fprintf(dot_file, "Node%zu -> ", i);
    }
    fprintf(dot_file, "Node%zu [style=invis, weight=6767] };\n", list->capacity - 1);

    // Create list info
    fprintf(dot_file, "ListInfo [shape=plaintext, label=<\n"
    " <TABLE BORDER=\"0\" CELLBORDER=\"1\" CELLSPACING=\"1\">\n"
    " <TR><TD COLSPAN=\"2\"><B>List info</B></TD></TR>\n"
    " <TR><TD ALIGN=\"left\">Size:</TD><TD><B>%zu</B></TD></TR>\n"
    " <TR><TD ALIGN=\"left\">Capacity:</TD><TD><B>%zu</B></TD></TR>\n", list->size, list->capacity);
    if (list->next_free == LIST_TERM_INDEX) {
        fprintf(dot_file, " <TR><TD ALIGN=\"left\">Next free:</TD><TD><FONT COLOR=\"red\">TERM</FONT></TD></TR>\n");
    } else {
        fprintf(dot_file, " <TR><TD ALIGN=\"left\">Next free:</TD><TD><B>%zu</B></TD></TR>\n", list->next_free);
    }

    fprintf(dot_file, " </TABLE>\n"
    ">];\n");

    // Create head, tail, next_free
    fprintf(dot_file, "Head [shape=box, style=rounded, fontsize=20, label=\"Head\"];\n");
    if (list->head != LIST_NULL_INDEX) {
        fprintf(dot_file, "Head -> Node%zu;\n", list->head);
    }
    fprintf(dot_file, "Tail [shape=box, style=rounded, fontsize=20, label=\"Tail\"];\n");
    if (list->tail != LIST_NULL_INDEX) {
        fprintf(dot_file, "Tail -> Node%zu;\n", list->tail);
    }
    fprintf(dot_file, "NextFree [shape=box, style=rounded, fontsize=20, label=\"Next Free\"];\n");
    if (list->next_free != LIST_TERM_INDEX) {
        fprintf(dot_file, "NextFree -> Node%zu;\n", list->next_free);
    }
    fprintf(dot_file, "{ rank=same; Head; Tail; NextFree };\n");

    // Create nodes
    fprintf(dot_file, "{ rank=same; \n");
    size_t color = 0;
    for (size_t i = 0; i < list->capacity; i++) {
        fprintf(dot_file, "Node%zu [shape=plaintext, label=<\n"
        " <TABLE BORDER=\"0\" CELLBORDER=\"1\" CELLSPACING=\"0\" STYLE=\"ROUNDED\">\n"
        "  <TR><TD PORT=\"head\" COLSPAN=\"2\"><FONT POINT-SIZE=\"20\" COLOR=\"#006400\"><B>[%zu]</B></FONT></TD></TR>\n", i, i);

        #ifdef SP_LIST_PRINTF_SPEC
        fprintf(dot_file, " <TR><TD ALIGN=\"left\">Value: </TD><TD><B>" SP_LIST_PRINTF_SPEC "</B></TD></TR>\n", list->data[i]);
        #endif

        if (list->next[i] != LIST_TERM_INDEX && list->next[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\">Next: </TD><TD PORT=\"next\"><FONT COLOR=\"#006400\"><B>%zu</B></FONT></TD></TR>\n", list->next[i]);
        } else if (list->next[i] == LIST_TERM_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\">Next: </TD><TD PORT=\"next\"><FONT COLOR=\"red\">TERM</FONT></TD></TR>\n");
        } else {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\">Next: </TD><TD PORT=\"next\"><FONT COLOR=\"blue\">NULL</FONT></TD></TR>\n");
        }

        if (list->prev[i] != LIST_TERM_INDEX && list->prev[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\" PORT=\"prev\">Prev: </TD><TD><FONT COLOR=\"#006400\"><B>%zu</B></FONT></TD></TR>\n", list->prev[i]);
        } else if (list->prev[i] == LIST_TERM_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\" PORT=\"prev\">Prev: </TD><TD><FONT COLOR=\"red\">TERM</FONT></TD></TR>\n");
        } else {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\" PORT=\"prev\">Prev: </TD><TD><FONT COLOR=\"blue\">NULL</FONT></TD></TR>\n");
        }

        fprintf(dot_file, " </TABLE>\n"
        ">];\n");

        if (list->next[i] != LIST_TERM_INDEX && list->next[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, "Node%zu -> Node%zu [color=\"%s\", penwidth=2, constraint=false];\n", i, list->next[i], colors[color % color_count]);
            color++;
        }

        if (list->prev[i] != LIST_TERM_INDEX && list->prev[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, "Node%zu -> Node%zu [color=\"%s\", penwidth=2, style=dashed, constraint=false];\n", i, list->prev[i], colors[color % color_count]);
            color++;
        }
    }
    fprintf(dot_file, "};\n");

    fprintf(dot_file, "}\n");
}

/* Verificator */

static void list_verify_fail(List* list, const char* expr_string, const char* comment, bool while_iterating, size_t node_index) {
    $raw;
    $fatal("[list_verify] List %p is corrupted.\n", list);
    $fatal("Comment: %s\n", comment);
    if (expr_string) {
        $fatal("Expression: %s\n", expr_string);
    }
    if (while_iterating) {
        $fatal("Index: %zu\n", node_index);
    }
    $endraw;

    FILE* file = fopen("list_dump.dot", "w");
    if (file) {
        list_dot_dump(list, file);
        $info("List dump saved to list_dump.dot");
        fclose(file);
    } else {
        $errno;
        $err("Error while opening file for dump");
    }

    $info("Terminating...");

    abort();
}

#define list_verify_check(list, expr, comment) if (!(expr)) list_verify_fail(list, #expr, comment, false, 0);
#define list_verify_iter_check(list, expr, comment, index) if (!(expr)) list_verify_fail(list, #expr, comment, true, index);

void list_verify(List* list) {
    assert(list != NULL);

    // Basic checks
    list_verify_check(list, list->capacity != 0, "List capacity can't be zero");
    list_verify_check(list, list->data != NULL, "List data array pointer is null");
    list_verify_check(list, list->next != NULL, "List next element array pointer is null");
    list_verify_check(list, list->prev != NULL, "List previous element array pointer is null");
    list_verify_check(list, list->size <= list->capacity, "List size is bigger than its capacity");
    list_verify_check(list, is_unreserved_index(list->capacity), "List capacity uses reserved value");

    // Special checks for empty, full and non-empty list
    if (list->size == 0) {
        list_verify_check(list, list->head == LIST_NULL_INDEX, "Head of an empty list is not null");
        list_verify_check(list, list->tail == LIST_NULL_INDEX, "Tail of an empty list is not null");
        list_verify_check(list, is_unreserved_index(list->next_free), "Invalid next_free on empty list");
    } else {
        list_verify_check(list, is_unreserved_index(list->head), "Invalid head value of a non-empty list");
        list_verify_check(list, is_unreserved_index(list->tail), "Invalid tail value of a non-empty list");
        list_verify_check(list, list->head < list->capacity, "List head points outside the list");
        list_verify_check(list, list->tail < list->capacity, "List tail points outside the list");
        list_verify_check(list, list->prev[list->head] == LIST_TERM_INDEX, "Invalid previous element value of list head (expected TERM)");
        list_verify_check(list, list->next[list->tail] == LIST_TERM_INDEX, "Invalid next element value of list tail (expected TERM)");
    }

    if (list->size == list->capacity) {
        list_verify_check(list, list->next_free == LIST_TERM_INDEX, "Invalid next_free value of a full list (expected TERM)");
    } else {
        list_verify_check(list, is_unreserved_index(list->next_free) && list->next_free < list->capacity, "Invalid next_free value of a non-full list");
    }

    // Iterate over the list
    if (list->size != 0) {
        size_t count = 0;
        size_t curr = list->head;

        while (curr != LIST_TERM_INDEX) {
            list_verify_iter_check(list, curr < list->capacity, "Found invalid next element index while iterating over a list", curr);
            list_verify_iter_check(list, list->next[curr] != LIST_NULL_INDEX, "Found element with null next element index while iterating over a list", curr);
            list_verify_iter_check(list, list->prev[curr] != LIST_NULL_INDEX, "Found element with null previous element index while iterating over a list", curr);
            count += 1;
            if (count > list->size) {
                list_verify_fail(list, NULL, "Found incorrect list size while iterating (list may have loops)", true, curr);
            }
            curr = list->next[curr];
        }

        if (count != list->size) {
            list_verify_fail(list, NULL, "Found incorrect list size after iterating", false, 0);
        }
    }

    // Iterate backwards
    if (list->size != 0) {
        size_t count = 0;
        size_t curr = list->tail;

        while (curr != LIST_TERM_INDEX) {
            list_verify_iter_check(list, curr < list->capacity, "Found invalid next element index while iterating over a list", curr);
            list_verify_iter_check(list, list->next[curr] != LIST_NULL_INDEX, "Found element with null next element index while iterating over a list", curr);
            list_verify_iter_check(list, list->prev[curr] != LIST_NULL_INDEX, "Found element with null previous element index while iterating over a list", curr);

            count += 1;
            if (count > list->size) {
                list_verify_fail(list, NULL, "Found incorrect list size while iterating (list may have loops)", true, curr);
            }
            curr = list->prev[curr];
        }

        if (count != list->size) {
            list_verify_fail(list, NULL, "Found incorrect list size after iterating", false, 0);
        }
    }

    // Iterate over free element list
    if (list->size != list->capacity) {
        size_t count = 0;
        size_t expected_count = list->capacity - list->size;
        size_t curr = list->next_free;

        while (curr != LIST_TERM_INDEX) {
            list_verify_iter_check(list, curr < list->capacity, "Found invalid next element index while iterating over a free element list", curr);
            list_verify_iter_check(list, list->next[curr] != LIST_NULL_INDEX, "Found element with null next element index while iterating over a free element list", curr);
            list_verify_iter_check(list, list->prev[curr] == LIST_NULL_INDEX, "Found free element with non-null previous element index", curr);

            count += 1;
            if (count > expected_count) {
                list_verify_fail(list, NULL, "Found incorrect free element list size while iterating", true, curr);
            }
            curr = list->next[curr];
        }

        if (count != expected_count) {
            list_verify_fail(list, NULL, "Found incorrect free element list size after iterating", false, 0);
        }
    }
}

#endif
#endif
