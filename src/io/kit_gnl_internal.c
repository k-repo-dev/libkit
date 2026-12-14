#include "kit_gnl_internal.h"
#include "kit/memory.h"
#include <errno.h>
#include <stdlib.h>

kit_gnl_node **kit_gnl_state(void)
{
    // the one static variable: each fd's leftover bytes
    static kit_gnl_node *head;

    return &head;
}

kit_gnl_node *kit_gnl_find(kit_gnl_node *head, int fd)
{
    while (head != NULL && head->fd != fd)
        head = head->next;
    return head;
}

void kit_gnl_drop(kit_gnl_node **head, int fd)
{
    kit_gnl_node *node;

    while (*head != NULL && (*head)->fd != fd)
        head = &(*head)->next;
    if (*head == NULL)
        return;
    node = *head;
    *head = node->next;
    free(node);
}

int kit_gnl_keep(kit_gnl_node **head, int fd, const char *src, size_t n)
{
    kit_gnl_node *node = malloc(sizeof *node + n);

    if (node == NULL) {
        errno = ENOMEM;
        return 0;
    }
    node->fd = fd;
    node->start = 0;
    node->len = n;
    kit_memcpy(node->data, src, n);
    node->next = *head;
    *head = node;
    return 1;
}

int kit_gnl_append(kit_gnl_line *line, const char *src, size_t n)
{
    size_t need = line->len + n + 1;

    if (need > line->cap) {
        // doubling keeps a long line linear: each byte is copied O(1) times
        size_t cap = line->cap * 2 > need ? line->cap * 2 : need;
        char *data = malloc(cap);

        if (data == NULL) {
            errno = ENOMEM;
            return 0;
        }
        if (line->len > 0)
            kit_memcpy(data, line->data, line->len);
        free(line->data);
        line->data = data;
        line->cap = cap;
    }
    kit_memcpy(line->data + line->len, src, n);
    line->len += n;
    return 1;
}
