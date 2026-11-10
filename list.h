/* SPisok */

// (Ничего не редактировать, текст в скобках убрать, оплата поступит на ваш счёт в течение 10 минут.
#ifdef EDITOR
typedef int ListElement_t;
#define SP_LIST_IMPLEMENTATION
#endif
// )

#ifndef SPLIST_H
#define SPLIST_H

#include <stddef.h>
#include <stdbool.h>
#include <assert.h>
#include <stdlib.h>
#include "spdebug.h"

// TODO: add prev

typedef struct {
    size_t size;
    size_t capacity;
    ListElement_t* data;
    size_t* next;
    size_t* prev;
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
} ListError;

#define LIST_NULL_INDEX SIZE_MAX
#define LIST_TERM_INDEX SIZE_MAX - 1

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
};

/* Functions */

ListError list_new(List** list_ptr, size_t capacity) {
    assert(list_ptr != NULL);

    if (*list_ptr != NULL) $warn("[list_new] Pointer to List structure is not null. You might overwrite an existing list.");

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

    for (size_t i = 0; i < capacity; i++) {
        next[i] = LIST_NULL_INDEX;
        prev[i] = LIST_NULL_INDEX;
    }

    list->head = LIST_NULL_INDEX;
    list->tail = LIST_NULL_INDEX;

    *list_ptr = list;

    $debug("[list_new] New list created at %p with capacity %zu", list, capacity);

    return LIST_OK;
}

static inline size_t list_get_next_free(List* list) {
    // WARNING: this implementation is terrible because it uses linear search.
    // It should be replaced in next versions.

    for (size_t i = 0; i < list->capacity; i++) {
        if (list->next[i] == LIST_NULL_INDEX) {
            return i;
        }
    }

    $fatal("[list_get_next_free] Couldn't find next free index in list %p. List structure may be corrupted.", list);
    abort();

    return LIST_NULL_INDEX;
}

static inline bool is_valid_index(size_t index) {
    return (index != LIST_NULL_INDEX && index != LIST_TERM_INDEX);
}

ListError list_get(List* list, size_t* index, ListElement_t* value) {
    assert(list != 0);
    assert(index != NULL);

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

ListError list_insert(List* list, size_t* pos, ListElement_t value) {
    assert(list != NULL);
    assert(pos != NULL);

    // Check for overflow
    if (list->size == list->capacity) {
        $debug("[list_insert] Can't insert element in list %p: no space left", list);
        return LIST_ERR_OVERFLOW;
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

    if (list->size == 0) return LIST_ERR_EMPTY;
    assert(is_valid_index(list->head));
    assert(is_valid_index(list->tail));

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

        assert(is_valid_index(prev_pos));

        list->next[prev_pos] = LIST_TERM_INDEX;
        list->tail = prev_pos;
    } else {
        if (pos >= list->capacity) return LIST_ERR_INVALID_INDEX;

        size_t prev_pos = list->prev[pos];
        size_t next_pos = list->next[pos];

        assert(is_valid_index(prev_pos));
        assert(is_valid_index(next_pos));

        list->next[prev_pos] = next_pos;
        list->prev[next_pos] = prev_pos;
    }

    list->next[pos] = LIST_NULL_INDEX;
    list->prev[pos] = LIST_NULL_INDEX;
    list->size -= 1;

    return LIST_OK;
}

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
    assert(list != NULL);
    assert(dot_file != NULL);
    ListError err = LIST_OK;

    fprintf(dot_file, "digraph List {\n"
                      "nodesep=0.5;\n"
    );

    // Specify order
    fprintf(dot_file, "{");
    for (size_t i = 0; i < list->capacity - 1; i++) {
        fprintf(dot_file, "Node%zu -> ", i);
    }
    fprintf(dot_file, "Node%zu [style=invis, weight=67] };\n", list->capacity - 1);

    // Create head & tail
    fprintf(dot_file, "Head [shape=box, style=rounded, fontsize=20, label=\"Head\"];\n");
    if (list->head != LIST_NULL_INDEX) {
        fprintf(dot_file, "Head -> Node%zu;\n", list->head);
    }
    fprintf(dot_file, "Tail [shape=box, style=rounded, fontsize=20, label=\"Tail\"];\n");
    if (list->tail != LIST_NULL_INDEX) {
        fprintf(dot_file, "Tail -> Node%zu;\n", list->tail);
    }
    fprintf(dot_file, "{ rank=same; Head; Tail };\n");

    // Create nodes
    fprintf(dot_file, "{ rank=same; \n");
    size_t color = 0;
    for (size_t i = 0; i < list->capacity; i++) {
        fprintf(dot_file, "Node%zu [shape=plaintext, label=<\n"
                          " <TABLE BORDER=\"0\" CELLBORDER=\"1\" CELLSPACING=\"0\" STYLE=\"ROUNDED\">\n"
                          "  <TR><TD PORT=\"head\" COLSPAN=\"2\"><FONT POINT-SIZE=\"20\" COLOR=\"#006400\"><B>[%zu]</B></FONT></TD></TR>\n", i, i);

        #ifdef SP_LIST_PRINTF_SPEC
        if (list->next[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\">Value: </TD><TD><B>" SP_LIST_PRINTF_SPEC "</B></TD></TR>\n", list->data[i]);
        }
        #endif

        if (list->next[i] != LIST_TERM_INDEX && list->next[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\">Next: </TD><TD PORT=\"next\"><FONT COLOR=\"#006400\"><B>%zu</B></FONT></TD></TR>\n", list->next[i]);
        } else if (list->next[i] == LIST_TERM_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\">Next: </TD><TD PORT=\"next\"><FONT COLOR=\"red\">TERM</FONT></TD></TR>\n");
        }

        if (list->prev[i] != LIST_TERM_INDEX && list->prev[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\" PORT=\"prev\">Prev: </TD><TD><FONT COLOR=\"#006400\"><B>%zu</B></FONT></TD></TR>\n", list->prev[i]);
        } else if (list->prev[i] == LIST_TERM_INDEX) {
            fprintf(dot_file, " <TR><TD ALIGN=\"left\" PORT=\"prev\">Prev: </TD><TD><FONT COLOR=\"red\">TERM</FONT></TD></TR>\n");
        }

        fprintf(dot_file, " </TABLE>\n"
                          ">];\n");

        if (list->next[i] != LIST_TERM_INDEX && list->next[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, "Node%zu -> Node%zu [color=\"%s\", penwidth=2];\n", i, list->next[i], colors[color % color_count]);
            color++;
        }

        if (list->prev[i] != LIST_TERM_INDEX && list->prev[i] != LIST_NULL_INDEX) {
            fprintf(dot_file, "Node%zu -> Node%zu [color=\"%s\", penwidth=2, style=dashed];\n", i, list->prev[i], colors[color % color_count]);
            color++;
        }
    }
    fprintf(dot_file, "};\n");

    fprintf(dot_file, "}\n");
}

void list_free(List** list_ptr) {
    assert(list_ptr != NULL);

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

#endif
#endif
