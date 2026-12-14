#define _XOPEN_SOURCE 700

#include "kit/io.h"
#include "kit/list.h"
#include "kit/memory.h"
#include "kit/string.h"
#include "kit_test.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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

// write data to an unlinked temp file and return an fd reading it from the
// start, or -1
static int gnl_file(const char *data, size_t len)
{
    char path[] = "/tmp/kit_test_alloc_XXXXXX";
    int fd = mkstemp(path);
    int rd;

    if (fd < 0)
        return -1;
    if (write(fd, data, len) != (ssize_t)len) {
        close(fd);
        return -1;
    }
    close(fd);
    rd = open(path, O_RDONLY);
    unlink(path);
    return rd;
}

// read fd to EOF or to the first NULL; returns the lines read before it, and
// whether the first one was first
static size_t gnl_read_all(int fd, const char *first, int *first_ok)
{
    size_t lines = 0;
    char *line;

    *first_ok = 0;
    while ((line = kit_get_next_line(fd)) != NULL) {
        if (lines == 0)
            *first_ok = strcmp(line, first) == 0;
        lines++;
        free(line);
    }
    return lines;
}

static void test_gnl_failures(const char *data, size_t len)
{
    int fd = gnl_file(data, len);
    size_t mallocs;
    size_t lines;
    int first_ok;

    fail_nth(0);
    lines = gnl_read_all(fd, "one\n", &first_ok);
    mallocs = malloc_calls;
    close(fd);
    CHECK_INT(lines, 6);
    CHECK_INT(first_ok, 1);
    for (size_t n = 1; n <= mallocs; n++) {
        fd = gnl_file(data, len);
        fail_nth(n);
        errno = 0;
        size_t got = gnl_read_all(fd, "one\n", &first_ok);
        CHECK_INT(errno, ENOMEM);
        CHECK_INT(malloc_calls, n);
        CHECK_INT(got <= lines, 1);
        close(fd);
        // the failure dropped the fd's state: a new file on the same fd
        // number starts with its own first line
        fail_nth(0);
        fd = gnl_file(data, len);
        CHECK_INT(gnl_read_all(fd, "one\n", &first_ok), (long long)lines);
        CHECK_INT(first_ok, 1);
        close(fd);
    }
}

// one fd read with kit_get_next_line, checked against the file's data
typedef struct gnl_reader {
    int fd;
    const char *data;
    size_t len;
    size_t off; // bytes matched so far
    int done;
} gnl_reader;

// read r's next line and check it; returns 0 on NULL with errno = ENOMEM,
// else 1 (marking r done at EOF)
static int gnl_step(gnl_reader *r)
{
    char *line;

    errno = 0;
    line = kit_get_next_line(r->fd);
    if (line == NULL) {
        r->done = 1;
        if (errno == ENOMEM)
            return 0;
        CHECK_INT(r->off, (long long)r->len);
        return 1;
    }
    size_t n = strlen(line);
    if (n > r->len - r->off || memcmp(line, r->data + r->off, n) != 0) {
        fprintf(stderr, "kit_get_next_line mismatch at byte %zu\n", r->off);
        kit_test_failures++;
        r->done = 1;
    }
    r->off += n;
    free(line);
    return 1;
}

// two files read in turn while the nth malloc fails: that call gives NULL
// with ENOMEM, and the other fd's saved bytes survive, so it still reads
// to EOF with every line right; returns the mallocs used with no failure
static size_t gnl_interleaved(size_t n, const char *a, const char *b,
                              size_t len)
{
    gnl_reader r[2] = {{gnl_file(a, len), a, len, 0, 0},
                       {gnl_file(b, len), b, len, 0, 0}};
    int failed = 0;
    size_t mallocs;

    fail_nth(n);
    while (!r[0].done || !r[1].done)
        for (int i = 0; i < 2; i++)
            if (!r[i].done && !gnl_step(&r[i])) {
                CHECK_INT(malloc_calls, (long long)n);
                failed++;
                fail_nth(0);
            }
    mallocs = malloc_calls;
    CHECK_INT(failed, n != 0);
    for (int i = 0; i < 2; i++) {
        kit_get_next_line_reset(r[i].fd);
        close(r[i].fd);
    }
    return mallocs;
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

    // kit_get_next_line: read a 6-line file, with lines shorter and longer
    // than the read buffer, failing each malloc in turn. The call that hits
    // the failure returns NULL with ENOMEM and frees the fd's saved state
    // (leak check in the sanitizer build), with no malloc after it.
    size_t gnl_len = 3 * 5000 + 20;
    char *gnl_data = malloc(gnl_len);
    if (gnl_data != NULL) {
        memset(gnl_data, 'x', gnl_len);
        memcpy(gnl_data, "one\ntwo\n", 8);
        gnl_data[5000] = '\n';
        gnl_data[5003] = '\n';
        gnl_data[gnl_len - 6] = '\n';
        test_gnl_failures(gnl_data, gnl_len);
    }
    free(gnl_data);

    // kit_get_next_line_reset: two fds read interleaved, failing each malloc
    // in turn; the other fd's state survives the failure
    size_t two_len = 4 * 5000;
    char *two_a = malloc(two_len);
    char *two_b = malloc(two_len);
    if (two_a != NULL && two_b != NULL) {
        for (size_t i = 0; i < two_len; i++) {
            two_a[i] = i % 3001 == 3000 ? '\n' : 'a';
            two_b[i] = i % 1777 == 1776 ? '\n' : 'b';
        }
        size_t two_mallocs = gnl_interleaved(0, two_a, two_b, two_len);
        for (size_t n = 1; n <= two_mallocs; n++)
            gnl_interleaved(n, two_a, two_b, two_len);
    }
    free(two_a);
    free(two_b);

    // a 1 MB line grows by doubling: a few dozen mallocs, not one per read
    gnl_len = (size_t)1 << 20;
    gnl_data = malloc(gnl_len);
    if (gnl_data != NULL) {
        memset(gnl_data, 'x', gnl_len);
        int fd = gnl_file(gnl_data, gnl_len);
        int first_ok;
        fail_nth(0);
        CHECK_INT(gnl_read_all(fd, "", &first_ok), 1);
        CHECK_INT(malloc_calls < 40, 1);
        close(fd);
    }
    free(gnl_data);

    return TEST_RESULT();
}
