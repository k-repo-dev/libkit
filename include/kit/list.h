#ifndef KIT_LIST_H
#define KIT_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kit_list {
    void *content;
    struct kit_list *next;
} kit_list;

kit_list *kit_lstnew(void *content);
void kit_lstadd_front(kit_list **lst, kit_list *node);
int kit_lstsize(kit_list *lst);
kit_list *kit_lstlast(kit_list *lst);
void kit_lstadd_back(kit_list **lst, kit_list *node);
void kit_lstdelone(kit_list *lst, void (*del)(void *));
void kit_lstclear(kit_list **lst, void (*del)(void *));
void kit_lstiter(kit_list *lst, void (*f)(void *));
kit_list *kit_lstmap(kit_list *lst, void *(*f)(void *), void (*del)(void *));

#ifdef __cplusplus
}
#endif

#endif
