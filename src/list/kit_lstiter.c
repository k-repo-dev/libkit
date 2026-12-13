#include "kit/list.h"
#include <stddef.h>

void kit_lstiter(kit_list *lst, void (*f)(void *))
{
    if (f == NULL)
        return;
    while (lst != NULL) {
        f(lst->content);
        lst = lst->next;
    }
}
