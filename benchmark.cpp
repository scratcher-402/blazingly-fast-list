#include <chrono>
#include <cassert>
#include <cstdio>
#include <list>

extern "C" {
    #define SP_LIST_IMPLEMENTATION
    typedef int ListElement_t;
    #include "list.h"
}

const size_t list_capacity = 10 * 1024;
const size_t list_min_capacity = 10;

namespace chr = std::chrono;
typedef chr::microseconds mcs;

mcs std_insert_test(std::list<int> std_list) {
    auto start = chr::steady_clock::now();

    for (size_t i = 0; i < list_capacity; i++) {
        std_list.push_back(i);
    }

    auto end = std::chrono::steady_clock::now();
    return chr::duration_cast<mcs>(end - start);
}

mcs std_pop_test(std::list<int> std_list) {
    auto start = chr::steady_clock::now();

    while (!std_list.empty()) {
        std_list.pop_front();
    }

    auto end = std::chrono::steady_clock::now();
    return chr::duration_cast<mcs>(end - start);
}

mcs fast_insert_test(List* fast_list) {
    auto start = chr::steady_clock::now();
    size_t pos = fast_list->tail;

    for (size_t i = 0; i < list_capacity; i++) {
        list_insert(fast_list, &pos, (int)(i & 0xffff));
    }

    auto end = std::chrono::steady_clock::now();
    return chr::duration_cast<mcs>(end - start);
}

mcs fast_pop_test(List* fast_list) {
    auto start = chr::steady_clock::now();
    ListError err = LIST_OK;

    do {
        assert(!err);
        err = list_delete(fast_list, fast_list->head);
    } while (err != LIST_ERR_EMPTY);

    auto end = std::chrono::steady_clock::now();
    return chr::duration_cast<mcs>(end - start);
}

void print_results(const char* name, mcs insert_time, mcs pop_time) {
    printf("---- %s:\n", name);

    printf("%15s: %10zu mcs\n", "Insert time", insert_time.count());
    printf("%15s: %10zu mcs\n", "Pop time", pop_time.count());
    printf("%15s: %10zu mcs\n", "Total time", insert_time.count() + pop_time.count());
}

int main() {
    std::list<int> std_list;
    List* fast_list = NULL;
    list_new(&fast_list, list_min_capacity);

    // Run tests
    mcs std_insert = std_insert_test(std_list);
    mcs std_pop = std_pop_test(std_list);
    mcs fast_insert = fast_insert_test(fast_list);
    mcs fast_pop = fast_pop_test(fast_list);

    // Print results
    print_results("std list", std_insert, std_pop);
    print_results("blazingly fast 🚀🚀🚀 list", fast_insert, fast_pop);

    list_free(&fast_list);
    return 0;
}
