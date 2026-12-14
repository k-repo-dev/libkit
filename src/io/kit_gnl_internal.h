#ifndef KIT_GNL_INTERNAL_H
#define KIT_GNL_INTERNAL_H

// Private to the library: shared by the get_next_line functions.
#include <limits.h>
#include <stddef.h>

// bytes asked of each read(); the KIT_GNL_BUFFER_SIZE CMake option sets it
#ifndef KIT_GNL_BUFFER_SIZE
#define KIT_GNL_BUFFER_SIZE 4096
#endif
_Static_assert(KIT_GNL_BUFFER_SIZE > 0 && KIT_GNL_BUFFER_SIZE <= INT_MAX,
               "KIT_GNL_BUFFER_SIZE must be from 1 to INT_MAX");

// the bytes of one fd left over after the last returned line: data[start]
// to data[start + len], in one allocation of the size they had when saved
typedef struct kit_gnl_node {
    int fd;
    size_t start;
    size_t len;
    struct kit_gnl_node *next;
    char data[];
} kit_gnl_node;

// a line being built; cap counts room for a closing '\0'
typedef struct kit_gnl_line {
    char *data;
    size_t len;
    size_t cap;
} kit_gnl_line;

// the head of the list of saved leftovers, shared by kit_get_next_line and
// kit_get_next_line_reset
kit_gnl_node **kit_gnl_state(void);
// fd's node in the list, or NULL
kit_gnl_node *kit_gnl_find(kit_gnl_node *head, int fd);
// unlink and free fd's node, if it has one
void kit_gnl_drop(kit_gnl_node **head, int fd);
// save n bytes of src as fd's leftover; 0 with errno = ENOMEM if malloc fails
int kit_gnl_keep(kit_gnl_node **head, int fd, const char *src, size_t n);
// append n bytes of src to line, doubling its capacity as needed; 0 with
// errno = ENOMEM if malloc fails (line is unchanged then)
int kit_gnl_append(kit_gnl_line *line, const char *src, size_t n);

#endif
