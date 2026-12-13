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

    return TEST_RESULT();
}
