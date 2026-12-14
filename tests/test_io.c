#define _XOPEN_SOURCE 700

#include "kit/io.h"
#include "kit_test.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// write all of data to fd
static void write_all(int fd, const char *data, size_t len)
{
    while (len > 0) {
        ssize_t n = write(fd, data, len);

        if (n <= 0) {
            kit_test_failures++;
            return;
        }
        data += n;
        len -= (size_t)n;
    }
}

// a temp file holding data, opened twice for reading (separate offsets) and
// already unlinked; returns 0, or -1 if a file call failed
static int open_twice(const char *data, size_t len, int *a, int *b)
{
    char path[] = "/tmp/kit_test_io_XXXXXX";
    int fd = mkstemp(path);

    if (fd < 0)
        return -1;
    write_all(fd, data, len);
    close(fd);
    *a = open(path, O_RDONLY);
    *b = open(path, O_RDONLY);
    unlink(path);
    if (*a < 0 || *b < 0)
        return -1;
    return 0;
}

// one file read two ways: kit_get_next_line on kfd, getline on lf (a second
// fd of the same file, with its own offset)
typedef struct gnl_pair {
    const char *what;
    int kfd;
    FILE *lf;
    char *lline;
    size_t lcap;
    size_t line;
    int done;
} gnl_pair;

// set up p for data; returns 0, or -1 (reported) if a file call failed
static int pair_open(gnl_pair *p, const char *what, const char *data,
                     size_t len)
{
    int lfd;

    p->what = what;
    p->lline = NULL;
    p->lcap = 0;
    p->line = 0;
    p->done = 0;
    if (open_twice(data, len, &p->kfd, &lfd) != 0 ||
        (p->lf = fdopen(lfd, "r")) == NULL) {
        fprintf(stderr, "kit_get_next_line: %s: file setup failed\n", what);
        kit_test_failures++;
        return -1;
    }
    return 0;
}

// compare the next line of both readers (length and bytes), or that both
// ended (with errno untouched); sets p->done at the end
static void pair_step(gnl_pair *p)
{
    char *k;
    ssize_t llen;
    int kerr;

    p->line++;
    errno = 0;
    k = kit_get_next_line(p->kfd);
    kerr = errno;
    llen = getline(&p->lline, &p->lcap, p->lf);
    if (k == NULL || llen < 0) {
        if (k != NULL || llen >= 0 || kerr != 0) {
            fprintf(stderr,
                    "kit_get_next_line mismatch: %s, line %zu: kit %s, "
                    "getline %s (errno %d)\n",
                    p->what, p->line, k ? "has a line" : "ended",
                    llen >= 0 ? "has a line" : "ended", kerr);
            kit_test_failures++;
        }
        free(k);
        p->done = 1;
        return;
    }
    // a line holding '\0' is compared by getline's length
    if (memcmp(k, p->lline, (size_t)llen) != 0 || k[llen] != '\0') {
        fprintf(stderr,
                "kit_get_next_line mismatch: %s, line %zu (%zd bytes)\n",
                p->what, p->line, llen);
        kit_test_failures++;
    }
    free(k);
}

static void pair_close(gnl_pair *p)
{
    free(p->lline);
    fclose(p->lf);
    close(p->kfd);
}

// read data with kit_get_next_line from one fd and getline from another,
// comparing every line's length and bytes and that both end together
static void test_get_next_line_case(const char *what, const char *data,
                                    size_t len)
{
    gnl_pair p;

    if (pair_open(&p, what, data, len) != 0)
        return;
    while (!p.done)
        pair_step(&p);
    pair_close(&p);
}

// n bytes of varied, newline-free text, then '\n' if newline is set
static char *make_line(size_t n, int newline)
{
    char *s = malloc(n + 1);

    if (s == NULL)
        return NULL;
    for (size_t i = 0; i < n; i++)
        s[i] = (char)('a' + i % 26);
    if (newline)
        s[n] = '\n';
    return s;
}

static void test_line_lengths(void)
{
    // shorter than, equal to and longer than the 4096-byte read buffer
    const size_t lengths[] = {1,    100,  4095, 4096, 4097,
                              8191, 8192, 8193, 20000};
    size_t total = 0;
    char *data = malloc(3 * (20000 + 1) * 9);

    if (data == NULL) {
        kit_test_failures++;
        return;
    }
    for (size_t i = 0; i < sizeof lengths / sizeof lengths[0]; i++) {
        char *line = make_line(lengths[i], 1);
        char what[64];

        if (line == NULL) {
            kit_test_failures++;
            break;
        }
        // the line alone, with and without '\n', and appended to the rest
        snprintf(what, sizeof what, "one %zu-byte line", lengths[i]);
        test_get_next_line_case(what, line, lengths[i] + 1);
        snprintf(what, sizeof what, "one %zu-byte line, no newline",
                 lengths[i]);
        test_get_next_line_case(what, line, lengths[i]);
        memcpy(data + total, line, lengths[i] + 1);
        total += lengths[i] + 1;
        free(line);
    }
    test_get_next_line_case("all the lengths in a row", data, total);
    test_get_next_line_case("all the lengths, no final newline", data,
                            total - 1);
    free(data);

    // one 1 MB line
    char *big = make_line(1 << 20, 1);
    if (big != NULL) {
        test_get_next_line_case("a 1 MB line", big, (1 << 20) + 1);
    }
    free(big);

    // 100,000 short lines (0 to 7 bytes): many calls per read() at the
    // usual sizes, many read() calls per line at size 1
    size_t many_len = 0;
    char *many = malloc(100000 * 8);
    if (many != NULL) {
        for (size_t i = 0; i < 100000; i++) {
            for (size_t j = 0; j < i % 8; j++)
                many[many_len++] = (char)('a' + j);
            many[many_len++] = '\n';
        }
        test_get_next_line_case("100,000 short lines", many, many_len);
    }
    free(many);
}

// text of `lines` lines whose lengths (0 to ~9000 bytes) vary with seed, so
// reads end mid-line and leave bytes saved; *len gets its size
static char *make_text(unsigned int seed, size_t lines, size_t *len)
{
    char *text = malloc(lines * 9001);

    *len = 0;
    if (text == NULL)
        return NULL;
    for (size_t i = 0; i < lines; i++) {
        size_t n = (i * 1237 + seed * 331) % 9000;

        for (size_t j = 0; j < n; j++)
            text[(*len)++] = (char)('a' + (j + seed) % 26);
        text[(*len)++] = '\n';
    }
    return text;
}

// three files read in turn (A, B, C, A, ...), and the same three with A
// read to EOF first, each compared with its own getline copy
static void test_interleaved(void)
{
    const char *names[] = {"interleaved A", "interleaved B", "interleaved C"};
    char *text[3];
    size_t len[3];
    gnl_pair p[3];
    int opened = 0;

    for (unsigned int i = 0; i < 3; i++)
        text[i] = make_text(i + 1, 8 + 3 * i, &len[i]);
    for (int round = 0; round < 2; round++) {
        opened = 0;
        for (int i = 0; i < 3 && text[i] != NULL; i++)
            if (pair_open(&p[i], names[i], text[i], len[i]) == 0)
                opened++;
        if (opened < 3)
            break;
        if (round == 1)
            while (!p[0].done)
                pair_step(&p[0]);
        while (!p[0].done || !p[1].done || !p[2].done)
            for (int i = 0; i < 3; i++)
                if (!p[i].done)
                    pair_step(&p[i]);
        for (int i = 0; i < 3; i++)
            pair_close(&p[i]);
    }
    if (opened < 3)
        kit_test_failures++;
    for (int i = 0; i < 3; i++)
        free(text[i]);
}

// compare one returned line with expected (len bytes), then free it
static void check_line(char *got, const char *expected, size_t len)
{
    if (expected == NULL) {
        CHECK_INT(got == NULL, 1);
    } else {
        CHECK_INT(got != NULL, 1);
        if (got != NULL) {
            CHECK_INT(memcmp(got, expected, len), 0);
            CHECK_INT(got[len], '\0');
        }
    }
    free(got);
}

int main(void)
{
    // kit_get_next_line
    test_get_next_line_case("empty file", "", 0);
    test_get_next_line_case("one newline", "\n", 1);
    test_get_next_line_case("short lines", "one\ntwo\nthree\n", 14);
    test_get_next_line_case("no final newline", "one\ntwo\nthree", 13);
    test_get_next_line_case("empty lines between", "a\n\n\nb\n\n", 7);
    char *empties = malloc(1000);
    if (empties != NULL) {
        memset(empties, '\n', 1000);
        test_get_next_line_case("1000 empty lines", empties, 1000);
    }
    free(empties);
    test_get_next_line_case("'\\0' bytes", "ab\0cd\n\0\n\0\0x\n\0", 14);
    test_get_next_line_case("'\\0' bytes, no final newline", "\0\0\nx\0", 5);
    test_line_lengths();

    // spot checks
    int a;
    int b;
    if (open_twice("chant\nerelle", 12, &a, &b) == 0) {
        check_line(kit_get_next_line(a), "chant\n", 6);
        check_line(kit_get_next_line(a), "erelle", 6);
        check_line(kit_get_next_line(a), NULL, 0);
        close(a);
        close(b);
    }

    // reads as little as possible: with the write end of a pipe still open,
    // a read() past the first '\n' would block (the test timeout catches it)
    int p[2];
    if (pipe(p) == 0) {
        write_all(p[1], "one\n", 4);
        check_line(kit_get_next_line(p[0]), "one\n", 4);
        write_all(p[1], "two\nthree", 9);
        close(p[1]);
        check_line(kit_get_next_line(p[0]), "two\n", 4);
        check_line(kit_get_next_line(p[0]), "three", 5);
        check_line(kit_get_next_line(p[0]), NULL, 0);
        close(p[0]);
    }

    // stdin: a pipe on fd 0
    int saved = dup(0);
    if (saved >= 0 && pipe(p) == 0) {
        write_all(p[1], "in\nput\n", 7);
        close(p[1]);
        dup2(p[0], 0);
        close(p[0]);
        check_line(kit_get_next_line(0), "in\n", 3);
        check_line(kit_get_next_line(0), "put\n", 4);
        check_line(kit_get_next_line(0), NULL, 0);
        dup2(saved, 0);
        close(saved);
    }

    // errors: NULL with errno set
    errno = 0;
    CHECK_INT(kit_get_next_line(-1) == NULL, 1);
    CHECK_INT(errno, EBADF);
    if (open_twice("x\n", 2, &a, &b) == 0) {
        close(a);
        close(b);
        errno = 0;
        CHECK_INT(kit_get_next_line(a) == NULL, 1);
        CHECK_INT(errno, EBADF);
    }
    int dir = open(".", O_RDONLY);
    if (dir >= 0) {
        errno = 0;
        CHECK_INT(kit_get_next_line(dir) == NULL, 1);
        CHECK_INT(errno, EISDIR);
        close(dir);
    }
    // a read error after saved bytes returns NULL, never the partial line:
    // "bc" is saved for the fd, then read() fails on the closed fd
    if (pipe(p) == 0) {
        write_all(p[1], "a\nbc", 4);
        close(p[1]);
        check_line(kit_get_next_line(p[0]), "a\n", 2);
        close(p[0]);
        errno = 0;
        CHECK_INT(kit_get_next_line(p[0]) == NULL, 1);
        CHECK_INT(errno, EBADF);
    }
    // a normal EOF leaves errno alone, whatever it was
    if (open_twice("last", 4, &a, &b) == 0) {
        check_line(kit_get_next_line(a), "last", 4);
        errno = 0;
        CHECK_INT(kit_get_next_line(a) == NULL, 1);
        CHECK_INT(errno, 0);
        errno = ERANGE;
        CHECK_INT(kit_get_next_line(a) == NULL, 1);
        CHECK_INT(errno, ERANGE);
        close(a);
        close(b);
    }

    // kit_get_next_line_reset
    test_interleaved();

    // fd reuse: after reset and close, a new file on the same fd number
    // starts with its own first line, not the old file's saved bytes
    int x;
    int y;
    if (open_twice("x1\nx2\nx3\n", 9, &x, &b) == 0) {
        close(b);
        check_line(kit_get_next_line(x), "x1\n", 3);
        kit_get_next_line_reset(x);
        close(x);
        if (open_twice("y1\ny2\n", 6, &y, &b) == 0) {
            CHECK_INT(y, x);
            check_line(kit_get_next_line(y), "y1\n", 3);
            check_line(kit_get_next_line(y), "y2\n", 3);
            check_line(kit_get_next_line(y), NULL, 0);
            close(y);
            close(b);
        }
    }

    // reset all: three half-read files leave nothing behind (the sanitizer
    // build's leak check)
    int half[3];
    int other[3];
    for (int i = 0; i < 3; i++)
        if (open_twice("h1\nh2\nh3\n", 9, &half[i], &other[i]) == 0) {
            close(other[i]);
            check_line(kit_get_next_line(half[i]), "h1\n", 3);
        } else
            half[i] = -1;
    kit_get_next_line_reset(-1);
    for (int i = 0; i < 3; i++)
        if (half[i] >= 0)
            close(half[i]);

    // no-op: resetting fds with nothing saved leaves a half-read fd alone
    if (open_twice("n1\nn2\n", 6, &a, &b) == 0) {
        check_line(kit_get_next_line(a), "n1\n", 3);
        kit_get_next_line_reset(b);
        kit_get_next_line_reset(9999);
        check_line(kit_get_next_line(a), "n2\n", 3);
        check_line(kit_get_next_line(a), NULL, 0);
        close(a);
        close(b);
    }

    // after a reset, reading continues from the read() position: the next
    // line starts at the fd's offset, so bytes that were read into the saved
    // state are gone (at the default size, all of them; at size 1, none)
    const char *cont = "one\ntwo\nthree\n";
    if (open_twice(cont, 14, &a, &b) == 0) {
        check_line(kit_get_next_line(a), "one\n", 4);
        kit_get_next_line_reset(a);
        off_t pos = lseek(a, 0, SEEK_CUR);
        if (pos < 14) {
            const char *next = cont + pos;
            check_line(kit_get_next_line(a), next,
                       (size_t)(strchr(next, '\n') - next) + 1);
        } else
            check_line(kit_get_next_line(a), NULL, 0);
        close(a);
        close(b);
    }

    return TEST_RESULT();
}
