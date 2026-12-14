#include "kit/io.h"
#include "kit/memory.h"
#include "kit_gnl_internal.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

// move fd's leftover up to and including its first '\n' (or all of it) into
// line; returns 1 if that ended the line, 0 if more must be read, -1 if
// malloc failed (the leftover is dropped then)
static int from_leftover(int fd, kit_gnl_line *line)
{
    kit_gnl_node **head = kit_gnl_state();
    kit_gnl_node *node = kit_gnl_find(*head, fd);
    const char *start;
    const char *nl;
    size_t take;

    if (node == NULL)
        return 0;
    start = node->data + node->start;
    nl = kit_memchr(start, '\n', node->len);
    take = nl != NULL ? (size_t)(nl - start) + 1 : node->len;
    if (!kit_gnl_append(line, start, take)) {
        kit_gnl_drop(head, fd);
        return -1;
    }
    node->start += take;
    node->len -= take;
    if (node->len == 0)
        kit_gnl_drop(head, fd);
    return nl != NULL;
}

// read into line until a '\n' or EOF, keeping what follows the '\n';
// returns 0, or -1 with errno from read() or ENOMEM
static int read_rest(int fd, kit_gnl_line *line)
{
    kit_gnl_node **head = kit_gnl_state();
    char *buf = malloc(KIT_GNL_BUFFER_SIZE);
    ssize_t n;
    int err = 0;

    if (buf == NULL) {
        errno = ENOMEM;
        return -1;
    }
    // stop at the first '\n': a further read() could block on a pipe
    while ((n = read(fd, buf, KIT_GNL_BUFFER_SIZE)) > 0) {
        const char *nl = kit_memchr(buf, '\n', (size_t)n);
        size_t take = nl != NULL ? (size_t)(nl - buf) + 1 : (size_t)n;

        if (!kit_gnl_append(line, buf, take) ||
            (take < (size_t)n &&
             !kit_gnl_keep(head, fd, buf + take, (size_t)n - take))) {
            err = ENOMEM;
            break;
        }
        if (nl != NULL)
            break;
    }
    if (n < 0)
        err = errno;
    free(buf);
    if (err != 0) {
        errno = err;
        return -1;
    }
    return 0;
}

char *kit_get_next_line(int fd)
{
    kit_gnl_line line = {NULL, 0, 0};
    int found = from_leftover(fd, &line);

    if (found == 0 && read_rest(fd, &line) != 0)
        found = -1;
    // on an error, never a partial line
    if (found < 0 || line.len == 0) {
        free(line.data);
        return NULL;
    }
    line.data[line.len] = '\0';
    return line.data;
}
