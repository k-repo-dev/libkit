#ifndef KIT_GNL_INTERNAL_H
#define KIT_GNL_INTERNAL_H

#include <limits.h>
#include <stddef.h>

#ifndef KIT_GNL_BUFFER_SIZE
#define KIT_GNL_BUFFER_SIZE 4096
#endif
_Static_assert(KIT_GNL_BUFFER_SIZE > 0 && KIT_GNL_BUFFER_SIZE <= INT_MAX,
               "KIT_GNL_BUFFER_SIZE must be from 1 to INT_MAX");

typedef struct kit_gnl_node {
    int fd;
    size_t start;
    size_t len;
    struct kit_gnl_node *next;
    char data[];
} kit_gnl_node;

typedef struct kit_gnl_line {
    char *data;
    size_t len;
    size_t cap;
} kit_gnl_line;

kit_gnl_node **kit_gnl_state(void);
kit_gnl_node *kit_gnl_find(kit_gnl_node *head, int fd);
void kit_gnl_drop(kit_gnl_node **head, int fd);
int kit_gnl_keep(kit_gnl_node **head, int fd, const char *src, size_t n);
int kit_gnl_append(kit_gnl_line *line, const char *src, size_t n);

#endif
