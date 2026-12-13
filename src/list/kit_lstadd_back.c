#include "kit/list.h"
#include <stddef.h>

void kit_lstadd_back(kit_list **lst, kit_list *node)
{
    if (lst == NULL || node == NULL)
        return;
    if (*lst == NULL)
        *lst = node;
    else
        kit_lstlast(*lst)->next = node;
}
