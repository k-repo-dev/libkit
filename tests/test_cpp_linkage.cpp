// Compiled as C++: if a header loses its extern "C" block, the calls below
// look for C++-mangled names and the test fails to link.
#include "kit.h"
#include "kit_test.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    // ascii
    CHECK_INT(kit_toupper('a'), 'A');

    // memory
    char dst[4] = "xyz";
    CHECK_INT(kit_memcpy(dst, "ab", 2) == dst, 1);
    CHECK_INT(memcmp(dst, "abz", 4), 0);
    int *zeros = static_cast<int *>(kit_calloc(3, sizeof(int)));
    CHECK_INT(zeros != nullptr, 1);
    CHECK_INT(zeros[0] + zeros[1] + zeros[2], 0);
    free(zeros);

    // string
    CHECK_INT(kit_strlen("hello"), 5);
    char *copy = kit_strdup("list");
    CHECK_INT(copy != nullptr, 1);
    CHECK_INT(strcmp(copy, "list"), 0);

    // list: the node owns copy, and kit_lstclear frees it through free
    kit_list *lst = kit_lstnew(copy);
    CHECK_INT(lst != nullptr, 1);
    CHECK_INT(kit_lstsize(lst), 1);
    kit_lstclear(&lst, free);
    CHECK_INT(lst == nullptr, 1);

    // print
    int fds[2];
    char buf[8] = {0};
    CHECK_INT(pipe(fds), 0);
    kit_putnbr_fd(-42, fds[1]);
    close(fds[1]);
    CHECK_INT(read(fds[0], buf, sizeof buf - 1), 3);
    close(fds[0]);
    CHECK_INT(strcmp(buf, "-42"), 0);
    CHECK_INT(kit_printf("%s", ""), 0);

    // io
    CHECK_INT(pipe(fds), 0);
    CHECK_INT(write(fds[1], "x\n", 2), 2);
    close(fds[1]);
    char *line = kit_get_next_line(fds[0]);
    close(fds[0]);
    CHECK_INT(line != nullptr && strcmp(line, "x\n") == 0, 1);
    free(line);

    return TEST_RESULT();
}
