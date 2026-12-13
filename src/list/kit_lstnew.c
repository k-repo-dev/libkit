#include "kit/list.h"
#include <stdlib.h>

kit_list *kit_lstnew(void *content)
{
    kit_list *node = malloc(sizeof(*node));

    if (node == NULL)
        return NULL;
    node->content = content;
    node->next = NULL;
    return node;
}
