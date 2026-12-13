#include "kit/list.h"
#include "kit/memory.h"
#include "kit/string.h"
#include "kit_test.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// This test links kit_alloc_fail, a copy of libkit built with
// malloc=kit_test_malloc (see tests/CMakeLists.txt), so every libkit
// allocation comes here. After fail_nth(n), the nth call returns NULL;
// fail_nth(0) never fails. This file itself uses the real malloc.
static size_t malloc_calls;
static size_t fail_at;

void *kit_test_malloc(size_t size);

void *kit_test_malloc(size_t size)
{
    malloc_calls++;
    if (fail_at != 0 && malloc_calls == fail_at)
        return NULL;
    return malloc(size);
}

static void fail_nth(size_t n)
{
    malloc_calls = 0;
    fail_at = n;
}

static char map_upper(unsigned int i, char c)
{
    (void)i;
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

// f and del for kit_lstmap: f copies the content with the real malloc
static int del_calls;

static void *map_copy(void *content)
{
    char *copy = malloc(strlen(content) + 1);

    if (copy != NULL)
        strcpy(copy, content);
    return copy;
}

static void del_free(void *content)
{
    del_calls++;
    free(content);
}

int main(void)
{
    // kit_calloc and kit_strdup: NULL and errno = ENOMEM
    fail_nth(1);
    errno = 0;
    CHECK_INT(kit_calloc(4, 4) == NULL, 1);
    CHECK_INT(errno, ENOMEM);

    fail_nth(1);
    errno = 0;
    CHECK_INT(kit_strdup("chanterelle") == NULL, 1);
    CHECK_INT(errno, ENOMEM);

    // single-allocation functions: NULL when their malloc fails
    fail_nth(1);
    CHECK_INT(kit_substr("chanterelle", 2, 4) == NULL, 1);
    fail_nth(1);
    CHECK_INT(kit_strjoin("chant", "erelle") == NULL, 1);
    fail_nth(1);
    CHECK_INT(kit_strtrim("  chant  ", " ") == NULL, 1);
    fail_nth(1);
    CHECK_INT(kit_itoa(-42) == NULL, 1);
    fail_nth(1);
    CHECK_INT(kit_strmapi("chant", map_upper) == NULL, 1);
    fail_nth(1);
    CHECK_INT(kit_lstnew("chant") == NULL, 1);

    // kit_split: 1 malloc for the array + 1 per word. Failing at any of
    // them returns NULL and frees what was built (leak check in the
    // sanitizer build); nothing is allocated after the failed call.
    const char *line = "one,two,,three,four";
    fail_nth(0);
    char **words = kit_split(line, ',');
    size_t split_mallocs = malloc_calls;
    CHECK_INT(split_mallocs, 5);
    for (size_t i = 0; words != NULL && words[i] != NULL; i++)
        free(words[i]);
    free(words);

    for (size_t n = 1; n <= split_mallocs; n++) {
        fail_nth(n);
        CHECK_INT(kit_split(line, ',') == NULL, 1);
        CHECK_INT(malloc_calls, n);
    }

    // kit_lstmap: 1 malloc per new node. Failing at node n returns NULL,
    // passes every mapped content so far to del (the failed node's too),
    // and frees every new node (leak check in the sanitizer build).
    const char *items[] = {"chant", "erel", "le", "x"};
    fail_nth(0);
    kit_list *source = NULL;
    for (size_t i = 0; i < 4; i++)
        kit_lstadd_back(&source, kit_lstnew((void *)items[i]));
    CHECK_INT(kit_lstsize(source), 4);

    for (size_t n = 1; n <= 4; n++) {
        fail_nth(n);
        del_calls = 0;
        CHECK_INT(kit_lstmap(source, map_copy, del_free) == NULL, 1);
        CHECK_INT(malloc_calls, n);
        CHECK_INT(del_calls, (long long)n);
    }

    fail_nth(0);
    kit_list *mapped = kit_lstmap(source, map_copy, del_free);
    CHECK_INT(kit_lstsize(mapped), 4);
    del_calls = 0;
    kit_lstclear(&mapped, del_free);
    CHECK_INT(del_calls, 4);
    while (source != NULL) {
        kit_list *next = source->next;
        free(source);
        source = next;
    }

    return TEST_RESULT();
}
