#include "kit/list.h"
#include <stdlib.h>

void kit_lstdelone(kit_list *lst, void (*del)(void *))
{
    if (lst == NULL || del == NULL)
        return;
    del(lst->content);
    free(lst);
}
