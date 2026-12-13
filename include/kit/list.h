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

#ifdef __cplusplus
}
#endif

#endif
