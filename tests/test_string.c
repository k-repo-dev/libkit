#define _XOPEN_SOURCE 700

#include "kit/string.h"
#include "kit_test.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NCASES (sizeof(cases) / sizeof(cases[0]))
#define SBUF 64

static const char *cases[] = {
    "",
    "a",
    "chantarelle",
    "two words",
    "line\nbreak\ttab",
    "\xff\xfe high bytes",
    ("a much longer string that goes well past sixteen or thirty-two "
     "bytes, so it covers more than one machine word"),
};

static void test_strlcpy_case(size_t len, size_t size)
{
    char src[SBUF];
    char expected[SBUF];
    char actual[SBUF];

    for (size_t i = 0; i < len; i++)
        src[i] = (char)('a' + i % 26);
    src[len] = '\0';

    for (size_t i = 0; i < SBUF; i++)
        expected[i] = actual[i] = '#';

    if (size > 0) {
        size_t copy = len < size - 1 ? len : size - 1;
        memcpy(expected, src, copy);
        expected[copy] = '\0';
    }

    size_t ret = kit_strlcpy(actual, src, size);

    CHECK_INT(ret, len);
    if (memcmp(expected, actual, SBUF) != 0) {
        fprintf(stderr, "kit_strlcpy mismatch: len=%zu size=%zu\n", len, size);
        kit_test_failures++;
    }
}

static void test_strlcat_case(size_t dlen, size_t slen, size_t size)
{
    char src[SBUF];
    char expected[SBUF];
    char actual[SBUF];

    for (size_t i = 0; i < slen; i++)
        src[i] = (char)('a' + i % 26);
    src[slen] = '\0';

    for (size_t i = 0; i < SBUF; i++)
        expected[i] = actual[i] = (i < dlen) ? (char)('A' + i % 26) : '#';
    expected[dlen] = actual[dlen] = '\0';

    size_t dl = dlen < size ? dlen : size;
    if (dl < size) {
        size_t room = size - dl - 1;
        size_t copy = slen < room ? slen : room;
        memcpy(expected + dl, src, copy);
        expected[dl + copy] = '\0';
    }

    size_t ret = kit_strlcat(actual, src, size);

    CHECK_INT(ret, dl + slen);
    if (memcmp(expected, actual, SBUF) != 0) {
        fprintf(stderr, "kit_strlcat mismatch: dlen=%zu slen=%zu size=%zu\n",
                dlen, slen, size);
        kit_test_failures++;
    }
}

static long long pos(const char *base, const char *p)
{
    return p == NULL ? -1 : (long long)(p - base);
}

static void test_strchr_case(const char *s, int c)
{
    long long expected = pos(s, strchr(s, c));
    long long actual = pos(s, kit_strchr(s, c));

    if (expected != actual) {
        fprintf(stderr,
                "kit_strchr mismatch: s=\"%s\" c=%d: got %lld, expected %lld\n",
                s, c, actual, expected);
        kit_test_failures++;
    }
}

static void test_strrchr_case(const char *s, int c)
{
    long long expected = pos(s, strrchr(s, c));
    long long actual = pos(s, kit_strrchr(s, c));

    if (expected != actual) {
        fprintf(
            stderr,
            "kit_strrchr mismatch: s=\"%s\" c=%d: got=%lld, expected=%lld\n", s,
            c, actual, expected);
        kit_test_failures++;
    }
}

static int sign(int x)
{
    return (x > 0) - (x < 0);
}

static void test_strncmp_case(const char *s1, const char *s2, size_t n)
{
    int expected = sign(strncmp(s1, s2, n));
    int actual = sign(kit_strncmp(s1, s2, n));

    if (expected != actual) {
        fprintf(stderr,
                "kit_strncmp mismatch: s1=\"%s\" s2=\"%s\" n=%zu: got %d, "
                "expected %d\n",
                s1, s2, n, actual, expected);
        kit_test_failures++;
    }
}

// strnstr is BSD-only (missing from glibc): reference = strstr on big cut to
// len
static long long ref_strnstr(const char *big, const char *little, size_t len)
{
    char cut[300];
    size_t n = strlen(big);

    if (n > len)
        n = len;
    memcpy(cut, big, n);
    cut[n] = '\0';
    return pos(cut, strstr(cut, little));
}

static void test_strnstr_case(const char *big, const char *little, size_t len)
{
    long long expected = ref_strnstr(big, little, len);
    long long actual = pos(big, kit_strnstr(big, little, len));

    if (expected != actual) {
        fprintf(stderr,
                "kit_strnstr mismatch: big=\"%s\" little=\"%s\" len=%zu: got "
                "%lld, expected %lld\n",
                big, little, len, actual, expected);
        kit_test_failures++;
    }
}

static void test_atoi_case(const char *s)
{
    int expected = atoi(s);
    int actual = kit_atoi(s);

    if (expected != actual) {
        fprintf(stderr, "kit_atoi mismatch: s=\"%s\": got %d, expected %d\n", s,
                actual, expected);
        kit_test_failures++;
    }
}

static void test_strdup_case(const char *s)
{
    size_t len = strlen(s);
    char *dup = kit_strdup(s);

    if (dup == NULL || dup == s || memcmp(dup, s, len + 1) != 0) {
        fprintf(stderr, "kit_strdup mismatch: s=\"%s\" len=%zu\n", s, len);
        kit_test_failures++;
    } else {
        // write every byte: ASan flags a copy shorter than len + 1
        memset(dup, '#', len + 1);
        CHECK_INT(strlen(s), len);
    }
    free(dup);
}

static void test_substr_case(const char *s, unsigned int start, size_t len)
{
    char expected[300];
    size_t slen = strlen(s);
    size_t n = 0;

    if (start < slen)
        n = slen - start < len ? slen - start : len;
    if (n > 0)
        memcpy(expected, s + start, n);
    expected[n] = '\0';

    char *actual = kit_substr(s, start, len);

    if (actual == NULL || memcmp(actual, expected, n + 1) != 0) {
        fprintf(stderr, "kit_substr mismatch: s=\"%s\" start=%u len=%zu\n", s,
                start, len);
        kit_test_failures++;
    } else {
        // write every byte: ASan flags a block shorter than n + 1
        memset(actual, '#', n + 1);
    }
    free(actual);
}

static void test_strjoin_case(const char *s1, const char *s2)
{
    char expected[600];
    size_t len1 = strlen(s1);
    size_t len2 = strlen(s2);

    memcpy(expected, s1, len1);
    memcpy(expected + len1, s2, len2 + 1);

    char *actual = kit_strjoin(s1, s2);

    if (actual == NULL || actual == s1 || actual == s2 ||
        memcmp(actual, expected, len1 + len2 + 1) != 0) {
        fprintf(stderr, "kit_strjoin mismatch: s1=\"%s\" s2=\"%s\"\n", s1, s2);
        kit_test_failures++;
    } else {
        // write every byte: ASan flags a block shorter than len1 + len2 + 1
        memset(actual, '#', len1 + len2 + 1);
    }
    free(actual);
}

static void test_strtrim_case(const char *s1, const char *set)
{
    char expected[300];
    int in_set[256] = {0};
    size_t start = strspn(s1, set);
    size_t end = strlen(s1);

    for (size_t i = 0; set[i] != '\0'; i++)
        in_set[(unsigned char)set[i]] = 1;
    while (end > start && in_set[(unsigned char)s1[end - 1]])
        end--;
    memcpy(expected, s1 + start, end - start);
    expected[end - start] = '\0';

    char *actual = kit_strtrim(s1, set);

    if (actual == NULL || memcmp(actual, expected, end - start + 1) != 0) {
        fprintf(stderr, "kit_strtrim mismatch: s1=\"%s\" set=\"%s\"\n", s1,
                set);
        kit_test_failures++;
    } else {
        // write every byte: ASan flags a block shorter than the result + 1
        memset(actual, '#', end - start + 1);
    }
    free(actual);
}

static void free_split(char **words)
{
    for (size_t i = 0; words != NULL && words[i] != NULL; i++) {
        // write every byte: ASan flags a word shorter than its length + 1
        memset(words[i], '#', strlen(words[i]) + 1);
        free(words[i]);
    }
    free(words);
}

static void test_split_case(const char *s, char c)
{
    // strtok also skips empty fields, so it gives the expected words
    char copy[300];
    char delim[2] = {c, '\0'};
    char *expected[300];
    size_t n = 0;

    strcpy(copy, s);
    for (char *t = strtok(copy, delim); t != NULL; t = strtok(NULL, delim))
        expected[n++] = t;

    char **actual = kit_split(s, c);
    int ok = (actual != NULL);

    for (size_t i = 0; ok && i < n; i++)
        ok = actual[i] != NULL && strcmp(actual[i], expected[i]) == 0;
    if (ok && actual[n] != NULL)
        ok = 0;
    if (!ok) {
        fprintf(stderr, "kit_split mismatch: s=\"%s\" c=%d\n", s, c);
        kit_test_failures++;
    }
    free_split(actual);
}

static void test_itoa_case(int n)
{
    char expected[SBUF];
    size_t len = (size_t)snprintf(expected, sizeof expected, "%d", n);
    char *actual = kit_itoa(n);

    if (actual == NULL || memcmp(actual, expected, len + 1) != 0) {
        fprintf(stderr, "kit_itoa mismatch: n=%d: got \"%s\"\n", n,
                actual == NULL ? "(null)" : actual);
        kit_test_failures++;
    } else {
        // write every byte: ASan flags a block shorter than len + 1
        memset(actual, '#', len + 1);
    }
    free(actual);
}

static char map_upper(unsigned int i, char c)
{
    (void)i;
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

static char map_index(unsigned int i, char c)
{
    (void)c;
    return (char)('0' + i % 10);
}

static char map_shift(unsigned int i, char c)
{
    return (char)(c + i);
}

// records every call, to check f runs once per char, in order
static unsigned int rec_index[300];
static char rec_char[300];
static size_t rec_calls;

static char map_record(unsigned int i, char c)
{
    if (rec_calls < 300) {
        rec_index[rec_calls] = i;
        rec_char[rec_calls] = c;
    }
    rec_calls++;
    return c;
}

static void test_strmapi_case(const char *s, char (*f)(unsigned int, char))
{
    char expected[300];
    size_t len = strlen(s);

    for (size_t i = 0; i < len; i++)
        expected[i] = f((unsigned int)i, s[i]);
    expected[len] = '\0';

    rec_calls = 0;
    char *actual = kit_strmapi(s, f);

    if (actual == NULL || actual == s ||
        memcmp(actual, expected, len + 1) != 0) {
        fprintf(stderr, "kit_strmapi mismatch: s=\"%s\"\n", s);
        kit_test_failures++;
    } else {
        // write every byte: ASan flags a block shorter than len + 1
        memset(actual, '#', len + 1);
    }
    free(actual);
}

static void iter_upper(unsigned int i, char *c)
{
    (void)i;
    if (*c >= 'a' && *c <= 'z')
        *c = (char)(*c - 32);
}

static void iter_index(unsigned int i, char *c)
{
    *c = (char)('0' + i % 10);
}

// records every call, to check f gets each char's own address, in order
static const char *iter_base;
static size_t iter_calls;
static int iter_bad;

static void iter_record(unsigned int i, char *c)
{
    if (i != iter_calls || c != iter_base + i)
        iter_bad = 1;
    iter_calls++;
}

static void test_striteri_case(const char *s, void (*f)(unsigned int, char *))
{
    size_t len = strlen(s);
    char expected[300];
    char *actual = malloc(len + 1);

    if (actual == NULL)
        return;
    memcpy(expected, s, len + 1);
    for (size_t i = 0; i < len; i++)
        f((unsigned int)i, &expected[i]);

    // exact-size copy: ASan flags any access past the '\0'
    memcpy(actual, s, len + 1);
    iter_base = actual;
    iter_calls = 0;
    iter_bad = 0;
    kit_striteri(actual, f);

    if (memcmp(actual, expected, len + 1) != 0 || iter_bad ||
        (f == iter_record && iter_calls != len)) {
        fprintf(stderr, "kit_striteri mismatch: s=\"%s\"\n", s);
        kit_test_failures++;
    }
    free(actual);
}

static void test_strnlen_case(const char *s, size_t maxlen)
{
    size_t got = kit_strnlen(s, maxlen);
    size_t want = strnlen(s, maxlen);

    if (got != want) {
        fprintf(stderr,
                "kit_strnlen mismatch: maxlen=%zu: got %zu, expected %zu\n",
                maxlen, got, want);
        kit_test_failures++;
    }
}

int main(void)
{
    // kit_strlen
    for (size_t i = 0; i < NCASES; i++)
        CHECK_INT(kit_strlen(cases[i]), strlen(cases[i]));

    // kit_strlcpy
    for (size_t len = 0; len <= 40; len++)
        for (size_t size = 0; size <= 48; size++)
            test_strlcpy_case(len, size);

    char buf[16];
    CHECK_INT(kit_strlcpy(buf, "chanterelle", 6), 11);
    CHECK_INT(strcmp(buf, "chant"), 0);
    CHECK_INT(kit_strlcpy(buf, "chanterelle", 12), 11);
    CHECK_INT(strcmp(buf, "chanterelle"), 0);

    char *hsrc = malloc(12);
    char *hdst = malloc(6);
    if (hsrc != NULL && hdst != NULL) {
        memcpy(hsrc, "chanterelle", 12);
        kit_strlcpy(hdst, hsrc, 6);
    }
    free(hsrc);
    free(hdst);

    // kit_strlcat
    for (size_t dlen = 0; dlen <= 20; dlen++)
        for (size_t slen = 0; slen <= 20; slen++)
            for (size_t size = 0; size <= 48; size++)
                test_strlcat_case(dlen, slen, size);

    char cat_short[10] = "chant";
    CHECK_INT(kit_strlcat(cat_short, "erelle", 10), 11);
    CHECK_INT(strcmp(cat_short, "chanterel"), 0);

    char cat_full[16] = "chant";
    CHECK_INT(kit_strlcat(cat_full, "erelle", 16), 11);
    CHECK_INT(strcmp(cat_full, "chanterelle"), 0);

    char *nonul = malloc(4);
    if (nonul != NULL) {
        memcpy(nonul, "abcd", 4);
        CHECK_INT(kit_strlcat(nonul, "xy", 4), 6);
        CHECK_INT(memcmp(nonul, "abcd", 4), 0);
    }
    free(nonul);

    // kit_strchr && kit_strrchr
    char all[256];
    for (int i = 1; i <= 255; i++)
        all[i - 1] = (char)i;
    all[255] = '\0';

    const char *strings[] = {"", "chanterelle", "aaaa", all};

    for (size_t k = 0; k < sizeof strings / sizeof strings[0]; k++)
        for (int c = -1; c <= 511; c++) {
            test_strchr_case(strings[k], c);
            test_strrchr_case(strings[k], c);
        }

    const char *mush = "chanterelle";
    CHECK_INT(pos(mush, kit_strchr(mush, 'e')), 5);
    CHECK_INT(pos(mush, kit_strchr(mush, '\0')), 11);
    CHECK_INT(pos(mush, kit_strchr(mush, 'z')), -1);
    CHECK_INT(pos(mush, kit_strchr(mush, 'c')), 0);
    CHECK_INT(pos(mush, kit_strrchr(mush, 'e')), 10);
    CHECK_INT(pos(mush, kit_strrchr(mush, '\0')), 11);
    CHECK_INT(pos(mush, kit_strrchr(mush, 'z')), -1);
    CHECK_INT(pos(mush, kit_strrchr(mush, 'c')), 0);

    char *hs = malloc(12);
    if (hs != NULL) {
        memcpy(hs, "chanterelle", 12);
        kit_strchr(hs, 'z');
        kit_strchr(hs, '\0');
        kit_strrchr(hs, 'z');
        kit_strrchr(hs, '\0');
    }
    free(hs);

    // kit_strncmp
    const char *cmp[] = {
        "",     "a",     "b",           "abc",         "abd",
        "abcd", "chant", "chanterelle", "chanterellf", "\x80",
        "\xff", "a\x80", "\x7f",
    };
    size_t ncmp = sizeof cmp / sizeof cmp[0];

    for (size_t i = 0; i < ncmp; i++)
        for (size_t j = 0; j < ncmp; j++)
            for (size_t n = 0; n <= 15; n++)
                test_strncmp_case(cmp[i], cmp[j], n);

    CHECK_INT(sign(kit_strncmp("chanterelle", "chant", 5)), 0);
    CHECK_INT(sign(kit_strncmp("chanterelle", "chant", 6)), 1);
    CHECK_INT(sign(kit_strncmp("abc", "abd", 2)), 0);
    CHECK_INT(sign(kit_strncmp("abc", "abd", 3)), -1);
    CHECK_INT(sign(kit_strncmp("\x80", "a", 1)), 1);
    CHECK_INT(sign(kit_strncmp("anything", "different", 0)), 0);

    char *h1 = malloc(4);
    char *h2 = malloc(5);
    char *raw = malloc(3);
    if (h1 != NULL && h2 != NULL && raw != NULL) {
        memcpy(h1, "abc", 4);
        memcpy(h2, "abcd", 5);
        memcpy(raw, "abc", 3);
        CHECK_INT(sign(kit_strncmp(h1, h2, 100)), -1);
        CHECK_INT(sign(kit_strncmp(h1, h1, 100)), 0);
        CHECK_INT(sign(kit_strncmp(raw, "abc", 3)), 0);
    }
    free(h1);
    free(h2);
    free(raw);

    // kit_strnstr
    const char *bigs[] = {
        "",        "a",           "aaa",      "chanterelle",
        "abababc", "mississippi", "\x80\xff", all,
    };
    const char *littles[] = {
        "",    "a",     "aa",   "aaaa", "b",   "c",
        "ab",  "abc",   "babc", "ell",  "lle", "chanterelle",
        "ssi", "issip", "\xff", "\x7f", all,
    };

    for (size_t b = 0; b < sizeof bigs / sizeof bigs[0]; b++)
        for (size_t l = 0; l < sizeof littles / sizeof littles[0]; l++)
            for (size_t len = 0; len <= strlen(bigs[b]) + 2; len++)
                test_strnstr_case(bigs[b], littles[l], len);

    const char *shroom = "chanterelle";
    CHECK_INT(pos(shroom, kit_strnstr(shroom, "ter", 11)), 4);
    CHECK_INT(pos(shroom, kit_strnstr(shroom, "ter", 7)), 4);
    CHECK_INT(pos(shroom, kit_strnstr(shroom, "ter", 6)), -1);
    CHECK_INT(pos(shroom, kit_strnstr(shroom, "", 0)), 0);
    CHECK_INT(pos(shroom, kit_strnstr(shroom, "c", 0)), -1);
    CHECK_INT(pos(shroom, kit_strnstr(shroom, "elle", (size_t)-1)), 7);
    CHECK_INT(pos(shroom, kit_strnstr(shroom, "lles", 100)), -1);

    char *nonterm = malloc(4);
    if (nonterm != NULL) {
        memcpy(nonterm, "abcd", 4);
        CHECK_INT(pos(nonterm, kit_strnstr(nonterm, "cd", 4)), 2);
        CHECK_INT(pos(nonterm, kit_strnstr(nonterm, "cde", 4)), -1);
        CHECK_INT(pos(nonterm, kit_strnstr(nonterm, "z", 4)), -1);
    }
    free(nonterm);

    // kit_atoi (out-of-range input is undefined behaviour, so stay in range)
    const char *prefixes[] = {"",  " ",    "\t\n\v\f\r ", "   ",
                              "x", "\x1c", "\x80"};
    const char *signs[] = {"", "+", "-", "+-", "-+", "--", "- "};
    const char *bodies[] = {
        "0",         "7",          "42",         "007",
        "123456789", "2147483647", "2147483648", "0000000000000000000012"};
    const char *suffixes[] = {"", "abc", " 12", "-3", ".5", "\x80", "9"};
    size_t nprefixes = sizeof prefixes / sizeof prefixes[0];
    size_t nsigns = sizeof signs / sizeof signs[0];
    size_t nbodies = sizeof bodies / sizeof bodies[0];
    size_t nsuffixes = sizeof suffixes / sizeof suffixes[0];
    char num[SBUF];

    for (size_t p = 0; p < nprefixes; p++)
        for (size_t g = 0; g < nsigns; g++)
            for (size_t b = 0; b < nbodies; b++)
                for (size_t x = 0; x < nsuffixes; x++) {
                    snprintf(num, sizeof num, "%s%s%s%s", prefixes[p], signs[g],
                             bodies[b], suffixes[x]);
                    // skip parses that would leave the int range
                    long long v = strtoll(num, NULL, 10);
                    if (v < INT_MIN || v > INT_MAX)
                        continue;
                    test_atoi_case(num);
                }

    for (long long v = INT_MIN; v <= INT_MAX; v += 65521) {
        snprintf(num, sizeof num, "%lld", v);
        test_atoi_case(num);
    }

    CHECK_INT(kit_atoi("  -42abc"), -42);
    CHECK_INT(kit_atoi("+17"), 17);
    CHECK_INT(kit_atoi("2147483647"), INT_MAX);
    CHECK_INT(kit_atoi("-2147483648"), INT_MIN);
    CHECK_INT(kit_atoi(""), 0);
    CHECK_INT(kit_atoi("+-5"), 0);
    CHECK_INT(kit_atoi("- 5"), 0);
    CHECK_INT(kit_atoi("\v\f 8"), 8);
    CHECK_INT(kit_atoi("x5"), 0);

    char *digits = malloc(3);
    if (digits != NULL) {
        memcpy(digits, "12", 3);
        CHECK_INT(kit_atoi(digits), 12);
    }
    free(digits);

    // kit_strdup
    for (size_t i = 0; i < NCASES; i++)
        test_strdup_case(cases[i]);
    test_strdup_case(all);

    char grow[SBUF];
    for (size_t len = 0; len < SBUF; len++) {
        for (size_t i = 0; i < len; i++)
            grow[i] = (char)('a' + i % 26);
        grow[len] = '\0';
        test_strdup_case(grow);
    }

    char *dup = kit_strdup("chanterelle");
    if (dup != NULL) {
        CHECK_INT(strcmp(dup, "chanterelle"), 0);
        dup[0] = 'C';
        CHECK_INT(strcmp(dup, "Chanterelle"), 0);
    }
    free(dup);

    char *exact = malloc(6);
    if (exact != NULL) {
        memcpy(exact, "chant", 6);
        char *copy = kit_strdup(exact);
        if (copy != NULL) {
            CHECK_INT(strcmp(copy, "chant"), 0);
            copy[0] = 'x';
            CHECK_INT(strcmp(exact, "chant"), 0);
        }
        free(copy);
    }
    free(exact);

    // kit_substr
    const char *subs[] = {"", "a", "chanterelle", "two words", all};

    for (size_t k = 0; k < sizeof subs / sizeof subs[0]; k++) {
        size_t slen = strlen(subs[k]);
        for (unsigned int start = 0; start <= slen + 2; start++) {
            for (size_t len = 0; len <= slen + 2; len++)
                test_substr_case(subs[k], start, len);
            test_substr_case(subs[k], start, SIZE_MAX);
        }
        test_substr_case(subs[k], UINT_MAX, 5);
        test_substr_case(subs[k], UINT_MAX, SIZE_MAX);
    }

    char *sub = kit_substr("chanterelle", 5, 3);
    if (sub != NULL)
        CHECK_INT(strcmp(sub, "ere"), 0);
    free(sub);

    sub = kit_substr("chanterelle", 5, 100);
    if (sub != NULL)
        CHECK_INT(strcmp(sub, "erelle"), 0);
    free(sub);

    sub = kit_substr("chanterelle", 20, 3);
    if (sub != NULL)
        CHECK_INT(strcmp(sub, ""), 0);
    free(sub);

    sub = kit_substr("chanterelle", 0, 0);
    if (sub != NULL)
        CHECK_INT(strcmp(sub, ""), 0);
    free(sub);

    CHECK_INT(kit_substr(NULL, 0, 5) == NULL, 1);
    CHECK_INT(kit_substr(NULL, 3, 0) == NULL, 1);

    char *src = malloc(12);
    if (src != NULL) {
        memcpy(src, "chanterelle", 12);
        sub = kit_substr(src, 7, 4);
        if (sub != NULL)
            CHECK_INT(strcmp(sub, "elle"), 0);
        free(sub);
    }
    free(src);

    // kit_strjoin
    for (size_t i = 0; i < NCASES; i++)
        for (size_t j = 0; j < NCASES; j++)
            test_strjoin_case(cases[i], cases[j]);
    test_strjoin_case(all, all);
    test_strjoin_case("", all);
    test_strjoin_case(all, "");

    char *joined = kit_strjoin("chant", "erelle");
    if (joined != NULL)
        CHECK_INT(strcmp(joined, "chanterelle"), 0);
    free(joined);

    joined = kit_strjoin("", "");
    if (joined != NULL)
        CHECK_INT(strcmp(joined, ""), 0);
    free(joined);

    CHECK_INT(kit_strjoin(NULL, "a") == NULL, 1);
    CHECK_INT(kit_strjoin("a", NULL) == NULL, 1);
    CHECK_INT(kit_strjoin(NULL, NULL) == NULL, 1);

    char *pre = malloc(6);
    char *suf = malloc(7);
    if (pre != NULL && suf != NULL) {
        memcpy(pre, "chant", 6);
        memcpy(suf, "erelle", 7);
        joined = kit_strjoin(pre, suf);
        if (joined != NULL) {
            CHECK_INT(strcmp(joined, "chanterelle"), 0);
            joined[0] = 'C';
            CHECK_INT(strcmp(pre, "chant"), 0);
        }
        free(joined);
    }
    free(pre);
    free(suf);

    // kit_strtrim
    const char *trims[] = {
        "",
        "a",
        "aaaa",
        "xxyx",
        "  chanterelle  ",
        "xyxchantxerellexyx",
        "\t\n trim me \n\t",
        "\xff\x80"
        "abc\x80\xff",
        all,
    };
    const char *sets[] = {
        "", " ", "x", "xy", " \t\n", "a", "abc", "\x80\xff", "chanterelle", all,
    };

    for (size_t i = 0; i < sizeof trims / sizeof trims[0]; i++)
        for (size_t j = 0; j < sizeof sets / sizeof sets[0]; j++)
            test_strtrim_case(trims[i], sets[j]);

    char *trimmed = kit_strtrim("  chanterelle  ", " ");
    if (trimmed != NULL)
        CHECK_INT(strcmp(trimmed, "chanterelle"), 0);
    free(trimmed);

    trimmed = kit_strtrim("xaxbx", "x");
    if (trimmed != NULL)
        CHECK_INT(strcmp(trimmed, "axb"), 0);
    free(trimmed);

    trimmed = kit_strtrim("xxyx", "xy");
    if (trimmed != NULL)
        CHECK_INT(strcmp(trimmed, ""), 0);
    free(trimmed);

    trimmed = kit_strtrim("abc", "");
    if (trimmed != NULL)
        CHECK_INT(strcmp(trimmed, "abc"), 0);
    free(trimmed);

    CHECK_INT(kit_strtrim(NULL, "x") == NULL, 1);
    CHECK_INT(kit_strtrim("x", NULL) == NULL, 1);
    CHECK_INT(kit_strtrim(NULL, NULL) == NULL, 1);

    char *padded = malloc(8);
    if (padded != NULL) {
        memcpy(padded, "--trim-", 8);
        trimmed = kit_strtrim(padded, "-");
        if (trimmed != NULL)
            CHECK_INT(strcmp(trimmed, "trim"), 0);
        free(trimmed);
    }
    free(padded);

    // kit_split
    const char *splits[] = {
        "",
        ",",
        ",,,",
        "a",
        "a,b",
        ",,a,,b,",
        "chanterelle",
        "one two  three ",
        "\xff,\x80,,\xff",
        all,
    };
    const char delims[] = {',', ' ', 'a', 'e', '\0', '\xff', '\x01'};

    for (size_t i = 0; i < sizeof splits / sizeof splits[0]; i++)
        for (size_t j = 0; j < sizeof delims; j++)
            test_split_case(splits[i], delims[j]);

    char **words = kit_split(",,a,,b,", ',');
    if (words != NULL) {
        CHECK_INT(strcmp(words[0], "a"), 0);
        CHECK_INT(strcmp(words[1], "b"), 0);
        CHECK_INT(words[2] == NULL, 1);
    }
    free_split(words);

    words = kit_split(",,,", ',');
    if (words != NULL)
        CHECK_INT(words[0] == NULL, 1);
    free_split(words);

    words = kit_split("", ',');
    if (words != NULL)
        CHECK_INT(words[0] == NULL, 1);
    free_split(words);

    words = kit_split("no delimiter", '\0');
    if (words != NULL) {
        CHECK_INT(strcmp(words[0], "no delimiter"), 0);
        CHECK_INT(words[1] == NULL, 1);
    }
    free_split(words);

    CHECK_INT(kit_split(NULL, ',') == NULL, 1);

    char *line = malloc(12);
    if (line != NULL) {
        memcpy(line, "chanterelle", 12);
        words = kit_split(line, 'e');
        if (words != NULL) {
            CHECK_INT(strcmp(words[0], "chant"), 0);
            CHECK_INT(strcmp(words[1], "r"), 0);
            CHECK_INT(strcmp(words[2], "ll"), 0);
            CHECK_INT(words[3] == NULL, 1);
        }
        free_split(words);
    }
    free(line);

    // kit_itoa
    for (int n = -1100; n <= 1100; n++)
        test_itoa_case(n);
    for (long long v = INT_MIN; v <= INT_MAX; v += 65521)
        test_itoa_case((int)v);
    for (long long p = 1; p <= INT_MAX; p *= 10) {
        // around every power of ten, where the digit count changes
        test_itoa_case((int)p - 1);
        test_itoa_case((int)p);
        test_itoa_case((int)-p);
        test_itoa_case((int)(1 - p));
    }
    test_itoa_case(INT_MAX);
    test_itoa_case(INT_MIN);
    test_itoa_case(INT_MIN + 1);

    char *itoa = kit_itoa(-2147483647 - 1);
    if (itoa != NULL)
        CHECK_INT(strcmp(itoa, "-2147483648"), 0);
    free(itoa);

    itoa = kit_itoa(0);
    if (itoa != NULL)
        CHECK_INT(strcmp(itoa, "0"), 0);
    free(itoa);

    itoa = kit_itoa(-42);
    if (itoa != NULL)
        CHECK_INT(strcmp(itoa, "-42"), 0);
    free(itoa);

    // kit_strmapi
    char (*mappers[])(unsigned int, char) = {map_upper, map_index, map_shift,
                                             map_record};

    for (size_t i = 0; i < NCASES; i++)
        for (size_t m = 0; m < sizeof mappers / sizeof mappers[0]; m++)
            test_strmapi_case(cases[i], mappers[m]);
    for (size_t m = 0; m < sizeof mappers / sizeof mappers[0]; m++)
        test_strmapi_case(all, mappers[m]);

    rec_calls = 0;
    char *mapped = kit_strmapi("chant", map_record);
    CHECK_INT(rec_calls, 5);
    for (size_t i = 0; i < 5; i++) {
        CHECK_INT(rec_index[i], i);
        CHECK_INT(rec_char[i], "chant"[i]);
    }
    free(mapped);

    rec_calls = 0;
    mapped = kit_strmapi("", map_record);
    CHECK_INT(rec_calls, 0);
    if (mapped != NULL)
        CHECK_INT(strcmp(mapped, ""), 0);
    free(mapped);

    mapped = kit_strmapi("chanterelle", map_upper);
    if (mapped != NULL)
        CHECK_INT(strcmp(mapped, "CHANTERELLE"), 0);
    free(mapped);

    mapped = kit_strmapi("aaaa", map_shift);
    if (mapped != NULL)
        CHECK_INT(strcmp(mapped, "abcd"), 0);
    free(mapped);

    CHECK_INT(kit_strmapi(NULL, map_upper) == NULL, 1);
    CHECK_INT(kit_strmapi("abc", NULL) == NULL, 1);
    CHECK_INT(kit_strmapi(NULL, NULL) == NULL, 1);

    char *word = malloc(6);
    if (word != NULL) {
        memcpy(word, "chant", 6);
        mapped = kit_strmapi(word, map_index);
        if (mapped != NULL)
            CHECK_INT(strcmp(mapped, "01234"), 0);
        free(mapped);
        CHECK_INT(strcmp(word, "chant"), 0);
    }
    free(word);

    // kit_striteri
    void (*iters[])(unsigned int, char *) = {iter_upper, iter_index,
                                             iter_record};

    for (size_t i = 0; i < NCASES; i++)
        for (size_t m = 0; m < sizeof iters / sizeof iters[0]; m++)
            test_striteri_case(cases[i], iters[m]);
    for (size_t m = 0; m < sizeof iters / sizeof iters[0]; m++)
        test_striteri_case(all, iters[m]);

    char iterated[] = "chanterelle";
    kit_striteri(iterated, iter_upper);
    CHECK_INT(strcmp(iterated, "CHANTERELLE"), 0);
    kit_striteri(iterated, iter_index);
    CHECK_INT(strcmp(iterated, "01234567890"), 0);

    char empty[] = "";
    iter_calls = 0;
    kit_striteri(empty, iter_record);
    CHECK_INT(iter_calls, 0);

    // NULL s or f: nothing happens, nothing crashes
    iter_calls = 0;
    kit_striteri(NULL, iter_record);
    CHECK_INT(iter_calls, 0);
    char keep[] = "keep";
    kit_striteri(keep, NULL);
    CHECK_INT(strcmp(keep, "keep"), 0);
    kit_striteri(NULL, NULL);

    // kit_strnlen
    for (size_t i = 0; i < NCASES; i++) {
        size_t len = strlen(cases[i]);
        for (size_t maxlen = 0; maxlen <= len + 2; maxlen++)
            test_strnlen_case(cases[i], maxlen);
        test_strnlen_case(cases[i], SIZE_MAX);
    }
    for (size_t maxlen = 0; maxlen <= 257; maxlen++)
        test_strnlen_case(all, maxlen);
    test_strnlen_case(all, SIZE_MAX);

    // exact-size heap buffers with no '\0': maxlen must stop the scan
    for (size_t len = 1; len <= SBUF; len++) {
        char *raw = malloc(len);
        if (raw == NULL)
            continue;
        memset(raw, 'x', len);
        for (size_t maxlen = 0; maxlen <= len; maxlen++)
            test_strnlen_case(raw, maxlen);
        free(raw);
    }

    CHECK_INT(kit_strnlen("chanterelle", 5), 5);
    CHECK_INT(kit_strnlen("chanterelle", 11), 11);
    CHECK_INT(kit_strnlen("chanterelle", 100), 11);
    CHECK_INT(kit_strnlen("chanterelle", 0), 0);
    CHECK_INT(kit_strnlen("", 0), 0);
    CHECK_INT(kit_strnlen("", 10), 0);
    CHECK_INT(kit_strnlen("ab\0cd", 5), 2);

    char *abcd = malloc(4);
    if (abcd != NULL) {
        memcpy(abcd, "abcd", 4);
        CHECK_INT(kit_strnlen(abcd, 4), 4);
        CHECK_INT(kit_strnlen(abcd, 3), 3);
    }
    free(abcd);

    return TEST_RESULT();
}
