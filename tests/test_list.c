#include "kit/list.h"
#include "kit_test.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_lstnew_case(void *content)
{
    kit_list *node = kit_lstnew(content);

    if (node == NULL || node->content != content || node->next != NULL) {
        fprintf(stderr, "kit_lstnew mismatch: content=%p\n", content);
        kit_test_failures++;
    } else {
        // write both fields: ASan flags a block smaller than a kit_list
        node->content = NULL;
        node->next = node;
    }
    free(node);
}

static void free_list(kit_list *lst)
{
    while (lst != NULL) {
        kit_list *next = lst->next;
        free(lst);
        lst = next;
    }
}

// del callbacks that record what they were given
static int del_calls;
static void *del_last;

static void del_free(void *content)
{
    del_calls++;
    del_last = content;
    free(content);
}

static void del_count(void *content)
{
    del_calls++;
    del_last = content;
}

// remembers the order of the contents it is given, then frees them
static void *del_seen[32];

static void del_record(void *content)
{
    if (del_calls < 32)
        del_seen[del_calls] = content;
    del_free(content);
}

// f callbacks for kit_lstiter
static void iter_bump(void *content)
{
    (*(int *)content)++;
}

static void *iter_seen[32];
static int iter_calls;

static void iter_note(void *content)
{
    if (iter_calls < 32)
        iter_seen[iter_calls] = content;
    iter_calls++;
}

// f callbacks for kit_lstmap
static void *map_double(void *content)
{
    int *doubled = malloc(sizeof(int));

    if (doubled != NULL)
        *doubled = *(int *)content * 2;
    return doubled;
}

static void *map_same(void *content)
{
    iter_note(content);
    return content;
}

static void *map_null(void *content)
{
    (void)content;
    return NULL;
}

int main(void)
{
    // kit_lstnew
    int number = 42;
    char word[] = "chanterelle";
    char *heap = malloc(16);

    test_lstnew_case(&number);
    test_lstnew_case(word);
    test_lstnew_case("literal");
    test_lstnew_case(heap);
    test_lstnew_case(NULL);
    free(heap);

    // NULL content is a valid value: the node is still created
    kit_list *empty = kit_lstnew(NULL);
    CHECK_INT(empty != NULL, 1);
    if (empty != NULL) {
        CHECK_INT(empty->content == NULL, 1);
        CHECK_INT(empty->next == NULL, 1);
    }
    free(empty);

    // every call gives a new node, and the nodes can be linked
    kit_list *nodes[100];
    for (int i = 0; i < 100; i++)
        nodes[i] = kit_lstnew(&nodes[i]);
    for (int i = 0; i < 100; i++) {
        CHECK_INT(nodes[i] != NULL, 1);
        if (nodes[i] == NULL)
            continue;
        CHECK_INT(nodes[i]->content == &nodes[i], 1);
        for (int j = 0; j < i; j++)
            CHECK_INT(nodes[i] == nodes[j], 0);
        if (i > 0 && nodes[i - 1] != NULL)
            nodes[i - 1]->next = nodes[i];
    }
    if (nodes[0] != NULL && nodes[1] != NULL)
        CHECK_INT(nodes[0]->next == nodes[1], 1);
    for (int i = 0; i < 100; i++)
        free(nodes[i]);

    kit_list *text = kit_lstnew(word);
    if (text != NULL) {
        CHECK_INT(strcmp(text->content, "chanterelle"), 0);
        CHECK_INT(text->content == word, 1);
    }
    free(text);

    // kit_lstadd_front
    int values[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    kit_list *added[10];
    kit_list *front = NULL;

    for (int i = 0; i < 10; i++) {
        added[i] = kit_lstnew(&values[i]);
        kit_lstadd_front(&front, added[i]);
        // the new node is the head right away
        CHECK_INT(front == added[i], 1);
    }
    // order is reversed: 9, 8, ..., 0, then NULL
    kit_list *walk = front;
    for (int i = 9; i >= 0; i--) {
        CHECK_INT(walk == added[i], 1);
        if (walk == NULL)
            break;
        CHECK_INT(*(int *)walk->content, i);
        walk = walk->next;
    }
    CHECK_INT(walk == NULL, 1);

    // NULL lst or NULL node: nothing changes, nothing crashes
    kit_lstadd_front(&front, NULL);
    CHECK_INT(front == added[9], 1);
    kit_list *spare = kit_lstnew(&values[0]);
    kit_lstadd_front(NULL, spare);
    if (spare != NULL)
        CHECK_INT(spare->next == NULL, 1);
    kit_lstadd_front(NULL, NULL);
    free(spare);
    free_list(front);

    // empty list: the node becomes the whole list
    kit_list *single = NULL;
    kit_list *only = kit_lstnew(word);
    kit_lstadd_front(&single, only);
    CHECK_INT(single == only, 1);
    if (single != NULL)
        CHECK_INT(single->next == NULL, 1);
    free_list(single);

    // kit_lstsize
    CHECK_INT(kit_lstsize(NULL), 0);

    kit_list *sized = NULL;
    kit_list *middle = NULL;
    for (int i = 1; i <= 50; i++) {
        kit_list *node = kit_lstnew(NULL);
        if (node == NULL)
            break;
        kit_lstadd_front(&sized, node);
        CHECK_INT(kit_lstsize(sized), i);
        if (i == 48)
            middle = node;
    }
    // counting doesn't change the list
    kit_list *head = sized;
    CHECK_INT(kit_lstsize(sized), 50);
    CHECK_INT(sized == head, 1);
    // counting from a middle node gives the rest of the list
    if (middle != NULL)
        CHECK_INT(kit_lstsize(middle), 48);
    free_list(sized);

    kit_list *one = kit_lstnew(word);
    CHECK_INT(kit_lstsize(one), 1);
    free_list(one);

    // kit_lstlast
    CHECK_INT(kit_lstlast(NULL) == NULL, 1);

    kit_list *tail = kit_lstnew(word);
    // a single node is its own last node
    CHECK_INT(kit_lstlast(tail) == tail, 1);

    kit_list *grown = tail;
    kit_list *inner = NULL;
    for (int i = 0; i < 30 && tail != NULL; i++) {
        kit_list *node = kit_lstnew(&values[i % 10]);
        if (node == NULL)
            break;
        // adding at the front keeps the first node last
        kit_lstadd_front(&grown, node);
        CHECK_INT(kit_lstlast(grown) == tail, 1);
        if (i == 15)
            inner = node;
    }
    // from a middle node: same last node; the list is unchanged
    if (inner != NULL)
        CHECK_INT(kit_lstlast(inner) == tail, 1);
    CHECK_INT(kit_lstsize(grown), 31);
    if (tail != NULL)
        CHECK_INT(tail->next == NULL, 1);
    free_list(grown);

    // kit_lstadd_back
    kit_list *back = NULL;
    kit_list *appended[10];

    for (int i = 0; i < 10; i++) {
        appended[i] = kit_lstnew(&values[i]);
        kit_lstadd_back(&back, appended[i]);
        // the head stays the first node, the new node is last
        CHECK_INT(back == appended[0], 1);
        CHECK_INT(kit_lstlast(back) == appended[i], 1);
        CHECK_INT(kit_lstsize(back), i + 1);
    }
    // order is kept: 0, 1, ..., 9, then NULL
    walk = back;
    for (int i = 0; i < 10; i++) {
        CHECK_INT(walk == appended[i], 1);
        if (walk == NULL)
            break;
        CHECK_INT(*(int *)walk->content, i);
        walk = walk->next;
    }
    CHECK_INT(walk == NULL, 1);

    // NULL lst or NULL node: nothing changes, nothing crashes
    kit_lstadd_back(&back, NULL);
    CHECK_INT(kit_lstsize(back), 10);
    kit_list *loose = kit_lstnew(word);
    kit_lstadd_back(NULL, loose);
    if (loose != NULL)
        CHECK_INT(loose->next == NULL, 1);
    kit_lstadd_back(NULL, NULL);
    free(loose);
    free_list(back);

    // appending a node that has a chain behind it appends the whole chain
    kit_list *first = NULL;
    kit_list *chain = NULL;
    for (int i = 0; i < 2; i++)
        kit_lstadd_back(&first, kit_lstnew(&values[i]));
    for (int i = 2; i < 5; i++)
        kit_lstadd_back(&chain, kit_lstnew(&values[i]));
    kit_list *chain_tail = kit_lstlast(chain);
    kit_lstadd_back(&first, chain);
    CHECK_INT(kit_lstsize(first), 5);
    CHECK_INT(kit_lstlast(first) == chain_tail, 1);
    free_list(first);

    // kit_lstdelone (the sanitizer build's leak check catches an unfreed
    // node or content, ASan a double free)
    char *owned = malloc(12);
    if (owned != NULL)
        memcpy(owned, "chanterelle", 12);
    kit_list *doomed = kit_lstnew(owned);
    if (doomed != NULL) {
        del_calls = 0;
        kit_lstdelone(doomed, del_free);
        CHECK_INT(del_calls, 1);
        CHECK_INT(del_last == owned, 1);
    } else {
        free(owned);
    }

    // only that node goes: the next node stays usable
    kit_list *pair = NULL;
    kit_lstadd_back(&pair, kit_lstnew(&values[0]));
    kit_list *survivor = kit_lstnew(&values[1]);
    kit_lstadd_back(&pair, survivor);
    if (pair != NULL && survivor != NULL && pair != survivor) {
        del_calls = 0;
        kit_lstdelone(pair, del_count);
        CHECK_INT(del_calls, 1);
        CHECK_INT(del_last == &values[0], 1);
        CHECK_INT(*(int *)survivor->content, 1);
        CHECK_INT(survivor->next == NULL, 1);
        free(survivor);
    } else {
        free_list(pair);
    }

    // NULL content is still handed to del
    kit_list *blank = kit_lstnew(NULL);
    del_calls = 0;
    del_last = &values[0];
    kit_lstdelone(blank, del_count);
    CHECK_INT(del_calls, 1);
    CHECK_INT(del_last == NULL, 1);

    // NULL lst or NULL del: nothing is called or freed
    del_calls = 0;
    kit_lstdelone(NULL, del_count);
    CHECK_INT(del_calls, 0);
    kit_list *kept = kit_lstnew(&values[2]);
    kit_lstdelone(kept, NULL);
    if (kept != NULL)
        CHECK_INT(*(int *)kept->content, 2);
    free(kept);
    kit_lstdelone(NULL, NULL);

    // kit_lstclear: every node and content freed (leak check in the
    // sanitizer build), first to last, and the list pointer set to NULL
    kit_list *cleared = NULL;
    void *contents[20];
    for (int i = 0; i < 20; i++) {
        contents[i] = malloc(8);
        kit_list *node = kit_lstnew(contents[i]);
        if (node == NULL) {
            free(contents[i]);
            contents[i] = NULL;
            continue;
        }
        kit_lstadd_back(&cleared, node);
    }
    int nodes_made = kit_lstsize(cleared);
    del_calls = 0;
    kit_lstclear(&cleared, del_record);
    CHECK_INT(cleared == NULL, 1);
    CHECK_INT(del_calls, nodes_made);
    for (int i = 0, k = 0; i < 20 && k < 32; i++) {
        if (contents[i] == NULL)
            continue;
        CHECK_INT(del_seen[k] == contents[i], 1);
        k++;
    }

    // clearing from the middle: only that node and its successors go
    kit_list *part = NULL;
    for (int i = 0; i < 4; i++)
        kit_lstadd_back(&part, kit_lstnew(&values[i]));
    if (part != NULL) {
        del_calls = 0;
        kit_lstclear(&part->next, del_count);
        CHECK_INT(part->next == NULL, 1);
        CHECK_INT(del_calls, 3);
        CHECK_INT(kit_lstsize(part), 1);
        CHECK_INT(*(int *)part->content, 0);
    }
    free_list(part);

    // empty list: del is never called, the pointer stays NULL
    kit_list *none = NULL;
    del_calls = 0;
    kit_lstclear(&none, del_count);
    CHECK_INT(del_calls, 0);
    CHECK_INT(none == NULL, 1);

    // NULL lst or NULL del: nothing is called or freed
    kit_list *intact = NULL;
    for (int i = 0; i < 3; i++)
        kit_lstadd_back(&intact, kit_lstnew(&values[i]));
    kit_list *intact_head = intact;
    del_calls = 0;
    kit_lstclear(&intact, NULL);
    CHECK_INT(intact == intact_head, 1);
    CHECK_INT(kit_lstsize(intact), 3);
    kit_lstclear(NULL, del_count);
    CHECK_INT(del_calls, 0);
    kit_lstclear(NULL, NULL);
    free_list(intact);

    // kit_lstiter
    int counters[8] = {0, 10, 20, 30, 40, 50, 60, 70};
    kit_list *iterated = NULL;
    for (int i = 0; i < 8; i++)
        kit_lstadd_back(&iterated, kit_lstnew(&counters[i]));
    int iter_size = kit_lstsize(iterated);

    // f changes every content in place, once
    kit_lstiter(iterated, iter_bump);
    for (int i = 0; i < iter_size; i++)
        CHECK_INT(counters[i], i * 10 + 1);

    // f sees every node's content, first to last
    iter_calls = 0;
    kit_lstiter(iterated, iter_note);
    CHECK_INT(iter_calls, iter_size);
    walk = iterated;
    for (int i = 0; i < iter_calls && i < 32 && walk != NULL; i++) {
        CHECK_INT(iter_seen[i] == walk->content, 1);
        walk = walk->next;
    }

    // the list itself is unchanged
    CHECK_INT(kit_lstsize(iterated), iter_size);

    // NULL f: nothing happens; NULL list: f is never called
    kit_lstiter(iterated, NULL);
    for (int i = 0; i < iter_size; i++)
        CHECK_INT(counters[i], i * 10 + 1);
    iter_calls = 0;
    kit_lstiter(NULL, iter_note);
    CHECK_INT(iter_calls, 0);
    kit_lstiter(NULL, NULL);
    free_list(iterated);

    // NULL content is handed to f too
    kit_list *holes = NULL;
    kit_lstadd_back(&holes, kit_lstnew(NULL));
    kit_lstadd_back(&holes, kit_lstnew(&counters[0]));
    iter_calls = 0;
    iter_seen[0] = &counters[0];
    kit_lstiter(holes, iter_note);
    CHECK_INT(iter_calls, kit_lstsize(holes));
    CHECK_INT(iter_seen[0] == NULL, 1);
    free_list(holes);

    // kit_lstmap
    kit_list *source = NULL;
    for (int i = 0; i < 10; i++)
        kit_lstadd_back(&source, kit_lstnew(&values[i]));
    int source_size = kit_lstsize(source);

    // a new list: same length and order, new nodes, f's results as content
    kit_list *mapped = kit_lstmap(source, map_double, del_free);
    CHECK_INT(kit_lstsize(mapped), source_size);
    kit_list *from = source;
    kit_list *to = mapped;
    for (int i = 0; i < source_size && from != NULL && to != NULL; i++) {
        CHECK_INT(to != from, 1);
        CHECK_INT(to->content != from->content, 1);
        if (to->content != NULL)
            CHECK_INT(*(int *)to->content, i * 2);
        from = from->next;
        to = to->next;
    }
    // the source list is untouched
    CHECK_INT(kit_lstsize(source), source_size);
    for (int i = 0; i < 10; i++)
        CHECK_INT(values[i], i);
    // clearing the new list frees every mapped content once (leak check)
    del_calls = 0;
    kit_lstclear(&mapped, del_free);
    CHECK_INT(del_calls, source_size);

    // f runs once per node, first to last
    iter_calls = 0;
    kit_list *same = kit_lstmap(source, map_same, del_count);
    CHECK_INT(iter_calls, source_size);
    walk = source;
    for (int i = 0; i < iter_calls && i < 32 && walk != NULL; i++) {
        CHECK_INT(iter_seen[i] == walk->content, 1);
        walk = walk->next;
    }
    free_list(same);

    // f returning NULL is a valid content: the node is still made
    kit_list *nulls = kit_lstmap(source, map_null, del_count);
    CHECK_INT(kit_lstsize(nulls), source_size);
    if (nulls != NULL)
        CHECK_INT(nulls->content == NULL, 1);
    free_list(nulls);

    // NULL list: empty result; NULL f or del: NULL, f is never called
    iter_calls = 0;
    CHECK_INT(kit_lstmap(NULL, map_same, del_count) == NULL, 1);
    CHECK_INT(kit_lstmap(source, NULL, del_count) == NULL, 1);
    CHECK_INT(kit_lstmap(source, map_same, NULL) == NULL, 1);
    CHECK_INT(kit_lstmap(NULL, NULL, NULL) == NULL, 1);
    CHECK_INT(iter_calls, 0);
    free_list(source);

    return TEST_RESULT();
}
