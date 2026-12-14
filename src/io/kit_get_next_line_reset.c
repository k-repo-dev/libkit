#include "kit/io.h"
#include "kit_gnl_internal.h"

void kit_get_next_line_reset(int fd)
{
    kit_gnl_node **head = kit_gnl_state();

    if (fd >= 0) {
        kit_gnl_drop(head, fd);
        return;
    }
    // fd < 0: every fd
    while (*head != NULL)
        kit_gnl_drop(head, (*head)->fd);
}
