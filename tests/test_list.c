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

    return TEST_RESULT();
}
