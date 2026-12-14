#define _XOPEN_SOURCE 700

#include "kit/print.h"
#include "kit_test.h"
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LONG_LEN 5000

// read everything written to f's fd, from the start, into a malloc'd buffer
static char *read_back(FILE *f, size_t *len)
{
    int fd = fileno(f);
    off_t size = lseek(fd, 0, SEEK_END);
    char *buf;
    size_t total = 0;
    ssize_t n = 1;

    if (size < 0 || lseek(fd, 0, SEEK_SET) != 0)
        return NULL;
    buf = malloc((size_t)size + 1);
    if (buf == NULL)
        return NULL;
    while (total < (size_t)size && n > 0) {
        n = read(fd, buf + total, (size_t)size - total);
        if (n > 0)
            total += (size_t)n;
    }
    *len = total;
    return buf;
}

// compare what libc and kit wrote to their temp files, and their return values
static void compare_output(FILE *lf, FILE *kf, int lret, int kret,
                           const char *what)
{
    size_t llen = 0;
    size_t klen = 0;
    char *l = NULL;
    char *k = NULL;

    if (lf != NULL && kf != NULL) {
        l = read_back(lf, &llen);
        k = read_back(kf, &klen);
    }
    if (l == NULL || k == NULL || lret != kret || llen != klen ||
        memcmp(l, k, llen) != 0) {
        fprintf(stderr,
                "kit_printf mismatch: fmt=%s: libc returned %d (%zu bytes), "
                "kit returned %d (%zu bytes)\n",
                what, lret, llen, kret, klen);
        kit_test_failures++;
    }
    free(l);
    free(k);
}

// run libc dprintf and kit_dprintf with the same arguments and compare them;
// only __VA_ARGS__, since C11 needs at least one argument for a "..."
#define CHECK_PRINTF(...)                                                      \
    do {                                                                       \
        FILE *lf_ = tmpfile();                                                 \
        FILE *kf_ = tmpfile();                                                 \
        int lret_ = -2;                                                        \
        int kret_ = -2;                                                        \
        if (lf_ != NULL && kf_ != NULL) {                                      \
            lret_ = dprintf(fileno(lf_), __VA_ARGS__);                         \
            kret_ = kit_dprintf(fileno(kf_), __VA_ARGS__);                     \
        }                                                                      \
        compare_output(lf_, kf_, lret_, kret_, #__VA_ARGS__);                  \
        if (lf_ != NULL)                                                       \
            fclose(lf_);                                                       \
        if (kf_ != NULL)                                                       \
            fclose(kf_);                                                       \
    } while (0)

// run kit_vdprintf on a temp file and check the bytes and the return value
// against hand-written expectations (for behaviour libc leaves undefined)
static void check_kit(const char *expected, size_t expected_len,
                      int expected_ret, const char *fmt, ...)
{
    FILE *f = tmpfile();
    va_list ap;
    int ret = -2;
    size_t len = 0;
    char *out = NULL;

    if (f != NULL) {
        va_start(ap, fmt);
        ret = kit_vdprintf(fileno(f), fmt, ap);
        va_end(ap);
        out = read_back(f, &len);
        fclose(f);
    }
    if (out == NULL || ret != expected_ret || len != expected_len ||
        memcmp(out, expected, len) != 0) {
        fprintf(stderr,
                "kit_printf mismatch: fmt=\"%s\": returned %d (%zu bytes), "
                "expected %d (%zu bytes)\n",
                fmt, ret, len, expected_ret, expected_len);
        kit_test_failures++;
    }
    free(out);
}

// The combination generator: every format is "%" flags width precision conv,
// built from the tables below and compared with libc for every value of the
// conversion's argument type. Later issues extend the tables: more flags in a
// conversion's row, and own loops (length, *) in run_generator.
//
// It runs tens of thousands of cases, so each case must be cheap: libc's
// output goes to memory with snprintf (the same formatting code as dprintf),
// and kit's is appended to one temp file and read back with one pread. The
// value lists are short (zero, small positive and negative, the extremes);
// the sections in main() test the full value lists without flags.
typedef enum { ARG_INT, ARG_UINT, ARG_STR, ARG_PTR } arg_kind;

static const int gen_ints[] = {0, 7, -42, 'A', INT_MIN, INT_MAX};
static const unsigned int gen_uints[] = {0, 7, 255, 0xdeadbeef, UINT_MAX};
static const char *const gen_strs[] = {"", "a", "chant", "chanterelle",
                                       "\xff high"};
static char gen_array[4];
static const void *const gen_ptrs[] = {gen_array, gen_array + 3, "literal"};

// each conversion with its argument type and the flags that apply to it
static const struct gen_conv {
    char conv;
    arg_kind kind;
    const char *flags;
    int precision; // 1 if a precision applies (compared with libc)
} gen_convs[] = {
    {'c', ARG_INT, "-", 0},    {'s', ARG_STR, "-", 1},
    {'p', ARG_PTR, "-", 0},    {'d', ARG_INT, "-0+ ", 1},
    {'i', ARG_INT, "-0+ ", 1}, {'u', ARG_UINT, "-0", 1},
    {'x', ARG_UINT, "-0#", 1}, {'X', ARG_UINT, "-0#", 1},
};

static const char *const gen_widths[] = {"",  "0",  "1",  "2",  "3",    "5",
                                         "8", "11", "14", "20", "10000"};

// none, a bare ".", and digit counts below, equal to and above the values'
static const char *const gen_precisions[] = {"",   ".",  ".0", ".1",  ".2",
                                             ".3", ".5", ".8", ".11", ".20"};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define GEN_BUF (1 << 15)

static FILE *gen_kit;
static off_t gen_offset;
static char gen_expected[GEN_BUF];
static char gen_actual[GEN_BUF];

static size_t gen_values(arg_kind kind)
{
    switch (kind) {
    case ARG_INT:
        return COUNT(gen_ints);
    case ARG_UINT:
        return COUNT(gen_uints);
    case ARG_STR:
        return COUNT(gen_strs);
    default:
        return COUNT(gen_ptrs);
    }
}

// compare libc's output (in gen_expected) with what kit appended to gen_kit
static void gen_compare(const char *fmt, int lret, int kret)
{
    int kfd = fileno(gen_kit);
    ssize_t got = -1;

    // ask for one byte more than libc wrote: getting exactly lret bytes also
    // proves kit wrote no extra ones, with no lseek per case
    if (lret >= 0 && lret < GEN_BUF)
        got = pread(kfd, gen_actual, (size_t)lret + 1, gen_offset);
    if (lret < 0 || lret >= GEN_BUF || kret != lret || got != lret ||
        memcmp(gen_actual, gen_expected, (size_t)lret) != 0) {
        fprintf(stderr,
                "kit_printf mismatch: fmt=\"%s\": libc returned %d, kit "
                "returned %d (read %zd bytes)\n",
                fmt, lret, kret, got);
        kit_test_failures++;
        // skip whatever kit wrote, so the next case starts clean
        gen_offset = lseek(kfd, 0, SEEK_END);
    } else
        gen_offset += lret;
}

static void gen_case(const char *fmt, arg_kind kind, size_t v)
{
    int kfd = fileno(gen_kit);
    int lret;
    int kret;

    switch (kind) {
    case ARG_INT:
        lret = snprintf(gen_expected, GEN_BUF, fmt, gen_ints[v]);
        kret = kit_dprintf(kfd, fmt, gen_ints[v]);
        break;
    case ARG_UINT:
        lret = snprintf(gen_expected, GEN_BUF, fmt, gen_uints[v]);
        kret = kit_dprintf(kfd, fmt, gen_uints[v]);
        break;
    case ARG_STR:
        lret = snprintf(gen_expected, GEN_BUF, fmt, gen_strs[v]);
        kret = kit_dprintf(kfd, fmt, gen_strs[v]);
        break;
    default:
        lret = snprintf(gen_expected, GEN_BUF, fmt, gen_ptrs[v]);
        kret = kit_dprintf(kfd, fmt, gen_ptrs[v]);
        break;
    }
    gen_compare(fmt, lret, kret);
}

// Length modifiers get their own, smaller loop: they only change how the
// argument is read, so each one runs with every flag subset but only a few
// widths and precisions, over the boundary values of its types. The value is
// passed with the type the modifier names (hh and h take an int, also one
// outside the smaller type's range).
typedef enum {
    T_INT,
    T_LONG,
    T_ULONG,
    T_LLONG,
    T_ULLONG,
    T_SIZE,
    T_PTRDIFF,
    T_INTMAX,
    T_UINTMAX
} gen_type;

static const intmax_t gen_hh[] = {0,         1,   -1,   SCHAR_MIN, SCHAR_MAX,
                                  UCHAR_MAX, 300, -129, INT_MIN,   INT_MAX};
static const intmax_t gen_h[] = {0,         1,     -1,     SHRT_MIN, SHRT_MAX,
                                 USHRT_MAX, 70000, -32769, INT_MIN,  INT_MAX};
static const intmax_t gen_l[] = {0, 1, -1, LONG_MIN, LONG_MAX};
static const uintmax_t gen_ul[] = {0, 1, (uintmax_t)LONG_MAX + 1, ULONG_MAX};
static const intmax_t gen_ll[] = {0, 1, -1, LLONG_MIN, LLONG_MAX};
static const uintmax_t gen_ull[] = {0, 1, (uintmax_t)LLONG_MAX + 1, ULLONG_MAX};
static const uintmax_t gen_size[] = {0, 1, SIZE_MAX / 2 + 1, SIZE_MAX};
static const intmax_t gen_ptrdiff[] = {0, 1, -1, PTRDIFF_MIN, PTRDIFF_MAX};
static const intmax_t gen_intmax[] = {0, 1, -1, INTMAX_MIN, INTMAX_MAX};
static const uintmax_t gen_uintmax[] = {0, 1, (uintmax_t)INTMAX_MAX + 1,
                                        UINTMAX_MAX};

// each modifier with the types and values for d i (signed) and u x X
// (unsigned); an unsigned list of NULL reuses the signed one (hh h t)
static const struct gen_length {
    const char *mod;
    gen_type stype;
    const intmax_t *svals;
    size_t ns;
    gen_type utype;
    const uintmax_t *uvals;
    size_t nu;
} gen_lengths[] = {
    {"hh", T_INT, gen_hh, COUNT(gen_hh), T_INT, NULL, 0},
    {"h", T_INT, gen_h, COUNT(gen_h), T_INT, NULL, 0},
    {"l", T_LONG, gen_l, COUNT(gen_l), T_ULONG, gen_ul, COUNT(gen_ul)},
    {"ll", T_LLONG, gen_ll, COUNT(gen_ll), T_ULLONG, gen_ull, COUNT(gen_ull)},
    // C11 has no signed size_t: ptrdiff_t, as in the library
    {"z", T_PTRDIFF, gen_ptrdiff, COUNT(gen_ptrdiff), T_SIZE, gen_size,
     COUNT(gen_size)},
    {"j", T_INTMAX, gen_intmax, COUNT(gen_intmax), T_UINTMAX, gen_uintmax,
     COUNT(gen_uintmax)},
    {"t", T_PTRDIFF, gen_ptrdiff, COUNT(gen_ptrdiff), T_PTRDIFF, NULL, 0},
};

static const char *const gen_len_widths[] = {"", "25"};
static const char *const gen_len_precisions[] = {"", ".0", ".25"};

// run one length case: s for the signed types, u for the unsigned ones
static void gen_length_case(const char *fmt, gen_type type, intmax_t s,
                            uintmax_t u)
{
    int kfd = fileno(gen_kit);
    int lret;
    int kret;

    switch (type) {
    case T_INT:
        lret = snprintf(gen_expected, GEN_BUF, fmt, (int)s);
        kret = kit_dprintf(kfd, fmt, (int)s);
        break;
    case T_LONG:
        lret = snprintf(gen_expected, GEN_BUF, fmt, (long)s);
        kret = kit_dprintf(kfd, fmt, (long)s);
        break;
    case T_ULONG:
        lret = snprintf(gen_expected, GEN_BUF, fmt, (unsigned long)u);
        kret = kit_dprintf(kfd, fmt, (unsigned long)u);
        break;
    case T_LLONG:
        lret = snprintf(gen_expected, GEN_BUF, fmt, (long long)s);
        kret = kit_dprintf(kfd, fmt, (long long)s);
        break;
    case T_ULLONG:
        lret = snprintf(gen_expected, GEN_BUF, fmt, (unsigned long long)u);
        kret = kit_dprintf(kfd, fmt, (unsigned long long)u);
        break;
    case T_SIZE:
        lret = snprintf(gen_expected, GEN_BUF, fmt, (size_t)u);
        kret = kit_dprintf(kfd, fmt, (size_t)u);
        break;
    case T_PTRDIFF:
        lret = snprintf(gen_expected, GEN_BUF, fmt, (ptrdiff_t)s);
        kret = kit_dprintf(kfd, fmt, (ptrdiff_t)s);
        break;
    case T_INTMAX:
        lret = snprintf(gen_expected, GEN_BUF, fmt, s);
        kret = kit_dprintf(kfd, fmt, s);
        break;
    default:
        lret = snprintf(gen_expected, GEN_BUF, fmt, u);
        kret = kit_dprintf(kfd, fmt, u);
        break;
    }
    gen_compare(fmt, lret, kret);
}

// the flags of mask's bits in all, as a string in out
static void flag_subset(const char *all, unsigned int mask, char *out)
{
    size_t f = 0;

    for (size_t b = 0; all[b] != '\0'; b++)
        if (mask & (1u << b))
            out[f++] = all[b];
    out[f] = '\0';
}

// every modifier with d i u x X, their flag subsets and the short width and
// precision lists
static void run_length_generator(void)
{
    char flags[8];
    char fmt[64];

    for (size_t l = 0; l < COUNT(gen_lengths); l++) {
        const struct gen_length *len = &gen_lengths[l];

        for (size_t c = 0; c < COUNT(gen_convs); c++) {
            const struct gen_conv *conv = &gen_convs[c];
            int is_signed = conv->conv == 'd' || conv->conv == 'i';
            int use_u = !is_signed && len->uvals != NULL;

            if (strchr("diuxX", conv->conv) == NULL)
                continue;
            for (unsigned int mask = 0; mask < (1u << strlen(conv->flags));
                 mask++) {
                flag_subset(conv->flags, mask, flags);
                for (size_t w = 0; w < COUNT(gen_len_widths); w++)
                    for (size_t p = 0; p < COUNT(gen_len_precisions); p++) {
                        snprintf(fmt, sizeof fmt, "%%%s%s%s%s%c", flags,
                                 gen_len_widths[w], gen_len_precisions[p],
                                 len->mod, conv->conv);
                        for (size_t v = 0; v < (use_u ? len->nu : len->ns); v++)
                            gen_length_case(fmt,
                                            use_u ? len->utype : len->stype,
                                            use_u ? 0 : len->svals[v],
                                            use_u ? len->uvals[v] : 0);
                    }
            }
        }
    }
}

// * gets its own loop too: every conversion and flag subset, with the width,
// the precision or both taken from int arguments, negative ones included
static const int gen_star_widths[] = {0, 3, -3, 12, -12};
static const int gen_star_precisions[] = {-1, 0, 2, 12, -7};

// call snprintf and kit_dprintf with the same arguments
#define GEN_CALL(...)                                                          \
    do {                                                                       \
        lret = snprintf(gen_expected, GEN_BUF, fmt, __VA_ARGS__);              \
        kret = kit_dprintf(kfd, fmt, __VA_ARGS__);                             \
    } while (0)

// run one * case: nstar int arguments (a, then b) before the value
static void gen_star_case(const char *fmt, arg_kind kind, size_t v, int nstar,
                          int a, int b)
{
    int kfd = fileno(gen_kit);
    int lret;
    int kret;

    switch (kind) {
    case ARG_INT:
        if (nstar == 1)
            GEN_CALL(a, gen_ints[v]);
        else
            GEN_CALL(a, b, gen_ints[v]);
        break;
    case ARG_UINT:
        if (nstar == 1)
            GEN_CALL(a, gen_uints[v]);
        else
            GEN_CALL(a, b, gen_uints[v]);
        break;
    case ARG_STR:
        if (nstar == 1)
            GEN_CALL(a, gen_strs[v]);
        else
            GEN_CALL(a, b, gen_strs[v]);
        break;
    default:
        if (nstar == 1)
            GEN_CALL(a, gen_ptrs[v]);
        else
            GEN_CALL(a, b, gen_ptrs[v]);
        break;
    }
    gen_compare(fmt, lret, kret);
}

// the spec shapes "*", ".*" and "*.*" for one conversion and flag string
static void run_star_shapes(const struct gen_conv *conv, const char *flags)
{
    char fmt[64];
    size_t nw = COUNT(gen_star_widths);
    size_t np = COUNT(gen_star_precisions);

    for (size_t v = 0; v < gen_values(conv->kind); v++) {
        snprintf(fmt, sizeof fmt, "%%%s*%c", flags, conv->conv);
        for (size_t w = 0; w < nw; w++)
            gen_star_case(fmt, conv->kind, v, 1, gen_star_widths[w], 0);
        if (!conv->precision)
            continue;
        snprintf(fmt, sizeof fmt, "%%%s.*%c", flags, conv->conv);
        for (size_t p = 0; p < np; p++)
            gen_star_case(fmt, conv->kind, v, 1, gen_star_precisions[p], 0);
        snprintf(fmt, sizeof fmt, "%%%s*.*%c", flags, conv->conv);
        for (size_t w = 0; w < nw; w++)
            for (size_t p = 0; p < np; p++)
                gen_star_case(fmt, conv->kind, v, 2, gen_star_widths[w],
                              gen_star_precisions[p]);
    }
}

static void run_star_generator(void)
{
    char flags[8];

    for (size_t c = 0; c < COUNT(gen_convs); c++)
        for (unsigned int mask = 0; mask < (1u << strlen(gen_convs[c].flags));
             mask++) {
            flag_subset(gen_convs[c].flags, mask, flags);
            run_star_shapes(&gen_convs[c], flags);
        }
}

static void run_generator(void)
{
    char flags[8];
    char fmt[64];

    gen_kit = tmpfile();
    if (gen_kit == NULL) {
        fprintf(stderr, "generator: tmpfile failed\n");
        kit_test_failures++;
        return;
    }
    for (size_t c = 0; c < COUNT(gen_convs); c++) {
        const struct gen_conv *conv = &gen_convs[c];

        // every subset of the conversion's flags
        for (unsigned int mask = 0; mask < (1u << strlen(conv->flags));
             mask++) {
            flag_subset(conv->flags, mask, flags);
            for (size_t w = 0; w < COUNT(gen_widths); w++) {
                size_t nprec = conv->precision ? COUNT(gen_precisions) : 1;
                for (size_t p = 0; p < nprec; p++) {
                    snprintf(fmt, sizeof fmt, "%%%s%s%s%c", flags,
                             gen_widths[w], gen_precisions[p], conv->conv);
                    for (size_t v = 0; v < gen_values(conv->kind); v++)
                        gen_case(fmt, conv->kind, v);
                }
            }
        }
    }
    run_length_generator();
    run_star_generator();
    fclose(gen_kit);
}

int main(void)
{
    // plain text. A non-literal format needs an argument: GCC warns about a
    // literal "" (-Wformat-zero-length) and about a non-literal format with
    // no arguments (-Wformat-security); libc and kit ignore the extra 0.
    const char *empty = "";
    char long_text[LONG_LEN + 1];
    for (size_t i = 0; i < LONG_LEN; i++)
        long_text[i] = (char)('a' + i % 26);
    long_text[LONG_LEN] = '\0';
    CHECK_PRINTF(empty, 0);
    CHECK_PRINTF("a");
    CHECK_PRINTF("chanterelle");
    CHECK_PRINTF("line\nbreak\ttab");
    CHECK_PRINTF("\xff\xfe high bytes");
    CHECK_PRINTF(long_text, 0);

    // %%
    CHECK_PRINTF("%%");
    CHECK_PRINTF("100%% sure");
    CHECK_PRINTF("%%%%%%");

    // %c, including '\0' and values outside 0-255
    for (int c = -1; c <= 511; c++) {
        CHECK_PRINTF("%c", c);
        CHECK_PRINTF("[%c]", c);
    }
    CHECK_PRINTF("%c%c%c", 'a', 0, 'b');

    // %s
    CHECK_PRINTF("%s", "");
    CHECK_PRINTF("%s", "a");
    CHECK_PRINTF("[%s]", "chanterelle");
    CHECK_PRINTF("%s", "\xff\xfe high bytes");
    CHECK_PRINTF("%s", long_text);
    CHECK_PRINTF("%s%s", "", "");

    // %d and %i: edges, powers of ten and their neighbours, a spread
    const int ints[] = {0,    1,       -1,          9,           -9,
                        10,   -10,     99,          -99,         100,
                        -100, INT_MIN, INT_MIN + 1, INT_MAX - 1, INT_MAX};
    for (size_t i = 0; i < sizeof ints / sizeof ints[0]; i++) {
        CHECK_PRINTF("%d", ints[i]);
        CHECK_PRINTF("%i", ints[i]);
        CHECK_PRINTF("[%d|%i]", ints[i], ints[i]);
    }
    for (long long p = 1; p < INT_MAX; p *= 10) {
        for (long long d = -1; d <= 1; d++) {
            CHECK_PRINTF("%d", (int)(p + d));
            CHECK_PRINTF("%i", (int)-(p + d));
        }
    }
    for (long long v = INT_MIN; v <= INT_MAX; v += 4294967LL) {
        CHECK_PRINTF("%d", (int)v);
        CHECK_PRINTF("%i", (int)v);
    }

    // %u, including negative ints, which libc converts to unsigned int
    const unsigned int uns[] = {0,
                                1,
                                9,
                                10,
                                99,
                                100,
                                (unsigned int)INT_MAX,
                                (unsigned int)INT_MAX + 1,
                                UINT_MAX - 1,
                                UINT_MAX};
    for (size_t i = 0; i < sizeof uns / sizeof uns[0]; i++)
        CHECK_PRINTF("%u", uns[i]);
    for (size_t i = 0; i < sizeof ints / sizeof ints[0]; i++)
        CHECK_PRINTF("%u", ints[i]);
    for (unsigned long long v = 0; v <= UINT_MAX; v += 4294967ULL)
        CHECK_PRINTF("%u", (unsigned int)v);
    CHECK_PRINTF("%d %i %u%%%s%c", -7, 8, 9u, "x", 'y');

    check_kit("-42", 3, 3, "%d", -42);
    check_kit("[42|-42]", 8, 8, "[%i|%d]", 42, -42);
    check_kit("0", 1, 1, "%u", 0u);
    check_kit("-2147483648", 11, 11, "%d", INT_MIN);
    check_kit("4294967295", 10, 10, "%u", UINT_MAX);
    check_kit("4294967295", 10, 10, "%u", -1);

    // %x and %X: edges, powers of 16 and their neighbours, a spread
    const unsigned int hexes[] = {
        0, 1, 9, 10, 15, 16, 255, 256, (unsigned int)INT_MAX, UINT_MAX};
    for (size_t i = 0; i < sizeof hexes / sizeof hexes[0]; i++) {
        CHECK_PRINTF("%x", hexes[i]);
        CHECK_PRINTF("%X", hexes[i]);
        CHECK_PRINTF("[%x|%X]", hexes[i], hexes[i]);
    }
    for (unsigned long long p = 1; p <= UINT_MAX; p *= 16) {
        CHECK_PRINTF("%x", (unsigned int)(p - 1));
        CHECK_PRINTF("%X", (unsigned int)p);
        CHECK_PRINTF("%x", (unsigned int)(p + 1));
    }
    for (unsigned long long v = 0; v <= UINT_MAX; v += 4294967ULL) {
        CHECK_PRINTF("%x", (unsigned int)v);
        CHECK_PRINTF("%X", (unsigned int)v);
    }

    // %p: stack, heap, a string literal, and offsets into an array
    int on_stack = 0;
    char array[16];
    void *block = malloc(32);
    CHECK_PRINTF("%p", (void *)&on_stack);
    CHECK_PRINTF("%p", (void *)"chanterelle");
    if (block != NULL)
        CHECK_PRINTF("[%p]", block);
    free(block);
    for (size_t i = 0; i < sizeof array; i++)
        CHECK_PRINTF("%p", (void *)(array + i));
    CHECK_PRINTF("%p %x %X %d", (void *)array, 3054u, 3054u, -3054);

    check_kit("ff", 2, 2, "%x", 255u);
    check_kit("FF", 2, 2, "%X", 255u);
    check_kit("0", 1, 1, "%x", 0u);
    check_kit("ffffffff", 8, 8, "%x", UINT_MAX);
    // decided: NULL prints glibc's "(nil)" (macOS libc prints "0x0")
    check_kit("(nil)", 5, 5, "%p", (void *)NULL);
    check_kit("[(nil)]", 7, 7, "[%p]", (void *)NULL);

    // several conversions in one format
    CHECK_PRINTF("%s has %c%c and is 100%% %s", "chanterelle", 'e', 'r',
                 "yellow");
    CHECK_PRINTF("%c%s%%%c", 'x', long_text, 'y');

    // spot checks, including the decided (undefined in C) cases
    check_kit("x", 1, 1, "%c", 'x');
    check_kit("\0", 1, 1, "%c", 0);
    check_kit("[chanterelle]", 13, 13, "[%s]", "chanterelle");
    check_kit("(null)", 6, 6, "%s", (char *)NULL);
    check_kit("[(null)]", 8, 8, "[%s]", (char *)NULL);
    check_kit("%y", 2, 2, "%y");
    check_kit("a%yb", 4, 4, "a%yb");
    check_kit("abc", 3, 3, "abc%");
    check_kit("", 0, 0, "%");

    // width and the - flag: every combination, compared with libc
    run_generator();

    check_kit("[   42]", 7, 7, "[%5d]", 42);
    check_kit("[42   ]", 7, 7, "[%-5d]", 42);
    check_kit("[  ab]", 6, 6, "[%4s]", "ab");
    check_kit("[ab  ]", 6, 6, "[%--4s]", "ab");
    // decided: width on %% is ignored; NULL text pads like any other text
    check_kit("[%]", 3, 3, "[%5%]");
    check_kit("[%]", 3, 3, "[%-5%]");
    check_kit("[  (null)]", 10, 10, "[%8s]", (char *)NULL);
    check_kit("[(null)  ]", 10, 10, "[%-8s]", (char *)NULL);
    check_kit("[   (nil)]", 10, 10, "[%8p]", (void *)NULL);
    check_kit("[(nil)   ]", 10, 10, "[%-8p]", (void *)NULL);
    // an unknown conversion prints its whole spec as-is, like glibc
    check_kit("[%-5y]", 6, 6, "[%-5y]");
    check_kit("ab", 2, 2, "ab%-5");

    // a width past INT_MAX, or a field that would pass INT_MAX in total,
    // fails with EOVERFLOW before writing the field
    // (volatile formats: the compiler can't see through them to the literal,
    // which it rejects as an overflow)
    const char *volatile width_over = "%2147483648d";
    const char *volatile width_huge = "%99999999999999999999d";
    const char *volatile width_total = "x%2147483647d";
    FILE *big = tmpfile();
    if (big != NULL) {
        errno = 0;
        CHECK_INT(kit_dprintf(fileno(big), width_over, 1), -1);
        CHECK_INT(errno, EOVERFLOW);
        errno = 0;
        CHECK_INT(kit_dprintf(fileno(big), width_huge, 1), -1);
        CHECK_INT(errno, EOVERFLOW);
        errno = 0;
        CHECK_INT(kit_dprintf(fileno(big), width_total, 1), -1);
        CHECK_INT(errno, EOVERFLOW);
        fclose(big);
    }

    // precision
    check_kit("007", 3, 3, "%.3d", 7);
    check_kit("ch", 2, 2, "%.2s", "chanterelle");
    check_kit("", 0, 0, "%.0d", 0);
    check_kit("[     ]", 7, 7, "[%5.0d]", 0);
    check_kit("-0042", 5, 5, "%.4d", -42);
    check_kit("000ff", 5, 5, "%.5x", 255u);
    // decided: NULL with a precision follows glibc, "(null)" only from 6 on
    check_kit("(null)", 6, 6, "%.6s", (char *)NULL);
    check_kit("(null)", 6, 6, "%.10s", (char *)NULL);
    check_kit("", 0, 0, "%.5s", (char *)NULL);
    check_kit("[   ]", 5, 5, "[%3.0s]", (char *)NULL);
    // decided: precision is ignored for %c, %p and %%
    check_kit("a", 1, 1, "%.3c", 'a');
    check_kit("0x1234", 6, 6, "%.10p", (void *)0x1234);
    check_kit("(nil)", 5, 5, "%.10p", (void *)NULL);
    check_kit("%", 1, 1, "%.3%");

    // exact-size heap buffer without '\0': ASan proves nothing past the
    // precision is read
    char *abcd = malloc(4);
    if (abcd != NULL) {
        memcpy(abcd, "abcd", 4);
        CHECK_PRINTF("%.4s", abcd);
        CHECK_PRINTF("[%-6.3s]", abcd);
        CHECK_PRINTF("%.0s", abcd);
    }
    free(abcd);

    // a precision past INT_MAX, or zeros that would pass INT_MAX in total
    // (volatile formats: the compiler can't see through them to the literal,
    // which it rejects as an overflow)
    const char *volatile prec_over = "%.2147483648d";
    const char *volatile prec_huge = "%.99999999999999999999s";
    const char *volatile prec_total = "x%.2147483647d";
    FILE *prec = tmpfile();
    if (prec != NULL) {
        errno = 0;
        CHECK_INT(kit_dprintf(fileno(prec), prec_over, 1), -1);
        CHECK_INT(errno, EOVERFLOW);
        errno = 0;
        CHECK_INT(kit_dprintf(fileno(prec), prec_huge, "a"), -1);
        CHECK_INT(errno, EOVERFLOW);
        errno = 0;
        CHECK_INT(kit_dprintf(fileno(prec), prec_total, 1), -1);
        CHECK_INT(errno, EOVERFLOW);
        fclose(prec);
    }

    // the 0 flag
    check_kit("00042", 5, 5, "%05d", 42);
    check_kit("-0042", 5, 5, "%05d", -42);
    check_kit("42   ", 5, 5, "%-05d", 42);
    check_kit("  042", 5, 5, "%05.3d", 42);
    check_kit("000ff", 5, 5, "%05x", 255u);
    check_kit("7", 1, 1, "%00d", 7);
    // decided: 0 is ignored for c s p % (glibc zero-pads %p)
    check_kit("    a", 5, 5, "%05c", 'a');
    check_kit("   ab", 5, 5, "%05s", "ab");
    check_kit(" 0x12", 5, 5, "%05p", (void *)0x12);
    check_kit("(nil)", 5, 5, "%03p", (void *)NULL);
    check_kit("%", 1, 1, "%05%");
    // zero padding past one write's buffer still goes after the sign
    CHECK_PRINTF("%01000d", -42);
    // (a variable: compilers warn that libc ignores 0 with -, which is the
    // point)
    const char *minus_zero = "%-01000d";
    CHECK_PRINTF(minus_zero, -42);

    // the #, + and space flags
    check_kit("0xff", 4, 4, "%#x", 255u);
    check_kit("0", 1, 1, "%#x", 0u);
    check_kit("0x0000ff", 8, 8, "%#08x", 255u);
    check_kit("+5", 2, 2, "%+d", 5);
    check_kit(" 5", 2, 2, "% d", 5);
    check_kit("+5", 2, 2, "%+ d", 5);
    check_kit("0XFF", 4, 4, "%#X", 255u);
    check_kit("0x00a", 5, 5, "%#.3x", 10u);
    check_kit("", 0, 0, "%#.0x", 0u);
    check_kit("-5", 2, 2, "% d", -5);
    check_kit("+0005", 5, 5, "%+05d", 5);
    check_kit("+0", 2, 2, "%+i", 0);
    // decided: # + and space are ignored for u c s p % (glibc prints %+p as
    // +0x12)
    check_kit("7", 1, 1, "%+u", 7u);
    check_kit("7", 1, 1, "% u", 7u);
    check_kit("7", 1, 1, "%#u", 7u);
    check_kit("a", 1, 1, "%+c", 'a');
    check_kit("a", 1, 1, "%#c", 'a');
    check_kit("ab", 2, 2, "% s", "ab");
    check_kit("0x12", 4, 4, "%+p", (void *)0x12);
    check_kit("0x12", 4, 4, "% p", (void *)0x12);
    check_kit("0x12", 4, 4, "%#p", (void *)0x12);
    check_kit("(nil)", 5, 5, "%+p", (void *)NULL);
    check_kit("%", 1, 1, "%+ #%");

    // length modifiers
    check_kit("-128", 4, 4, "%hhd", SCHAR_MIN);
    check_kit("44", 2, 2, "%hhd", 300);
    check_kit("255", 3, 3, "%hhu", -1);
    check_kit("-1", 2, 2, "%hd", 65535);
    check_kit("ffff", 4, 4, "%hx", -1);
    check_kit("-9223372036854775808", 20, 20, "%lld", LLONG_MIN);
    check_kit("18446744073709551615", 20, 20, "%llu", ULLONG_MAX);
    check_kit("42", 2, 2, "%zu", (size_t)42);
    check_kit("-42", 3, 3, "%zd", (ptrdiff_t)-42);
    check_kit("-7", 2, 2, "%td", (ptrdiff_t)-7);
    check_kit("FF", 2, 2, "%jX", (uintmax_t)255);
    check_kit("+0000000000005", 14, 14, "%+014ld", 5L);
    // decided: l is ignored for c and s (no wide characters), and every
    // modifier is ignored for p and %
    check_kit("a", 1, 1, "%lc", 'a');
    check_kit("ab", 2, 2, "%ls", "ab");
    check_kit("0x12", 4, 4, "%lp", (void *)0x12);
    check_kit("0x12", 4, 4, "%hhp", (void *)0x12);
    check_kit("%", 1, 1, "%ll%");
    check_kit("%", 1, 1, "%z%");

    // * width and precision
    check_kit("[   42]", 7, 7, "[%*d]", 5, 42);
    check_kit("[42   ]", 7, 7, "[%*d]", -5, 42);
    check_kit("ch", 2, 2, "%.*s", 2, "chanterelle");
    check_kit("chanterelle", 11, 11, "%.*s", -1, "chanterelle");
    check_kit("    0042", 8, 8, "%*.*d", 8, 4, 42);
    check_kit("7     |", 7, 7, "%0*d|", -6, 7);
    check_kit("", 0, 0, "%.*d", 0, 0);
    check_kit("[  x]", 5, 5, "[%*c]", 3, 'x');
    // decided: an INT_MIN width has no positive int, so it overflows
    // (volatile format: the compiler rejects the literal as an overflow)
    const char *volatile star_width = "%*d";
    errno = 0;
    CHECK_INT(kit_dprintf(-1, star_width, INT_MIN, 1), -1);
    CHECK_INT(errno, EOVERFLOW);

    // write errors return -1
    errno = 0;
    CHECK_INT(kit_dprintf(-1, "abc"), -1);
    CHECK_INT(errno, EBADF);
    FILE *f = tmpfile();
    if (f != NULL) {
        int closed = dup(fileno(f));
        close(closed);
        CHECK_INT(kit_dprintf(closed, "%s", "abc"), -1);
        fclose(f);
    }

    // exact-size heap string: ASan catches a read past its '\0'
    char *heap = malloc(12);
    if (heap != NULL) {
        memcpy(heap, "chanterelle", 12);
        CHECK_PRINTF("%s", heap);
        CHECK_PRINTF("[%s|%s]", heap, heap);
    }
    free(heap);

    // kit_printf writes to fd 1: point fd 1 at a temp file for the check
    FILE *out = tmpfile();
    int saved = dup(1);
    if (out != NULL && saved >= 0 && dup2(fileno(out), 1) == 1) {
        int ret = kit_printf("x%cz%s", 'y', "!");
        dup2(saved, 1);
        size_t len = 0;
        char *text = read_back(out, &len);
        CHECK_INT(ret, 4);
        CHECK_INT(text != NULL && len == 4 && memcmp(text, "xyz!", 4) == 0, 1);
        free(text);
    }
    if (saved >= 0)
        close(saved);
    if (out != NULL)
        fclose(out);

    return TEST_RESULT();
}
