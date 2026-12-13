#include "kit/list.h"
#include <stddef.h>

kit_list *kit_lstmap(kit_list *lst, void *(*f)(void *), void (*del)(void *))
{
    kit_list *mapped = NULL;
    kit_list *tail = NULL;
    kit_list *node;
    void *content;

    if (f == NULL || del == NULL)
        return NULL;
    while (lst != NULL) {
        content = f(lst->content);
        node = kit_lstnew(content);
        if (node == NULL) {
            del(content);
            kit_lstclear(&mapped, del);
            return NULL;
        }
        if (mapped == NULL)
            mapped = node;
        else
            tail->next = node;
        tail = node;
        lst = lst->next;
    }
    return mapped;
}
