#include "kit/list.h"
#include <stddef.h>

void kit_lstclear(kit_list **lst, void (*del)(void *))
{
    kit_list *next;

    if (lst == NULL || del == NULL)
        return;
    while (*lst != NULL) {
        next = (*lst)->next;
        kit_lstdelone(*lst, del);
        *lst = next;
    }
}
