#include "kit/list.h"
#include <stddef.h>

int kit_lstsize(kit_list *lst)
{
    int size = 0;

    while (lst != NULL) {
        size++;
        lst = lst->next;
    }
    return size;
}
