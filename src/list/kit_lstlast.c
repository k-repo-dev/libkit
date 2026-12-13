#include "kit/list.h"
#include <stddef.h>

kit_list *kit_lstlast(kit_list *lst)
{
    if (lst == NULL)
        return NULL;
    while (lst->next != NULL)
        lst = lst->next;
    return lst;
}
