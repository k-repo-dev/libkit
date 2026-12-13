#include "kit/list.h"
#include <stddef.h>

void kit_lstadd_front(kit_list **lst, kit_list *node)
{
    if (lst == NULL || node == NULL)
        return;
    node->next = *lst;
    *lst = node;
}
