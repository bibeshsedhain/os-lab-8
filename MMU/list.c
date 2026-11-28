#include <stdio.h>
#include <stdlib.h>

#include "list.h"

// Allocate and initialize an empty linked list.
list_t *list_alloc(void) {
    list_t *list = malloc(sizeof(list_t));

    if (list == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    list->head = NULL;

    return list;
}

// Allocate a linked-list node containing a memory block.
node_t *node_alloc(block_t *blk) {
    node_t *node = malloc(sizeof(node_t));

    if (node == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    node->blk = blk;
    node->next = NULL;

    return node;
}

// Release a node without releasing its associated memory block.
void node_free(node_t *node) {
    free(node);
}

// Release the list and all memory blocks owned by it.
void list_free(list_t *l) {
    if (l == NULL) {
        return;
    }

    node_t *current = l->head;

    while (current != NULL) {
        node_t *next = current->next;

        free(current->blk);
        free(current);

        current = next;
    }

    free(l);
}

// Calculate block size using inclusive memory addresses.
static int get_block_size(const block_t *blk) {
    return blk->end - blk->start + 1;
}

// Display all memory blocks in the list.
void list_print(list_t *l) {
    node_t *current = l->head;

    if (current == NULL) {
        printf("list is empty\n");
    }

    while (current != NULL) {
        block_t *blk = current->blk;

        printf("PID=%d START:%d END:%d",
               blk->pid, blk->start, blk->end);

        current = current->next;
    }
}

// Return the total number of nodes in the list.
int list_length(list_t *l) {
    node_t *current = l->head;
    int count = 0;

    while (current != NULL) {
        count++;
        current = current->next;
    }

    return count;
}

// Insert a block at the end of the list.
void list_add_to_back(list_t *l, block_t *blk) {
    node_t *new_node = node_alloc(blk);

    node_t **position = &l->head;

    while (*position != NULL) {
        position = &(*position)->next;
    }

    *position = new_node;
}

// Insert a block at the beginning of the list.
void list_add_to_front(list_t *l, block_t *blk) {
    node_t *new_node = node_alloc(blk);

    new_node->next = l->head;
    l->head = new_node;
}

// Insert a block at the specified index.
void list_add_at_index(list_t *l, block_t *blk, int index) {
    node_t *new_node = node_alloc(blk);

    node_t **position = &l->head;
    int i = 0;

    while (*position != NULL && i < index) {
        position = &(*position)->next;
        i++;
    }

    new_node->next = *position;
    *position = new_node;
}

// Insert a block in ascending physical address order.
void list_add_ascending_by_address(list_t *l, block_t *blk) {
    node_t *new_node = node_alloc(blk);

    node_t **position = &l->head;

    // Find the first block with a greater start address.
    while (*position != NULL &&
           (*position)->blk->start <= blk->start) {

        position = &(*position)->next;
    }

    new_node->next = *position;
    *position = new_node;
}

// BEST FIT: maintain blocks from smallest to largest.
void list_add_ascending_by_blocksize(list_t *l, block_t *blk) {
    int size = get_block_size(blk);

    node_t *new_node = node_alloc(blk);
    node_t **position = &l->head;

    // Equal-sized blocks retain FIFO insertion order.
    while (*position != NULL &&
           get_block_size((*position)->blk) <= size) {

        position = &(*position)->next;
    }

    new_node->next = *position;
    *position = new_node;
}

// WORST FIT: maintain blocks from largest to smallest.
void list_add_descending_by_blocksize(list_t *l, block_t *blk) {
    int size = get_block_size(blk);

    node_t *new_node = node_alloc(blk);
    node_t **position = &l->head;

    // Equal-sized blocks retain FIFO insertion order.
    while (*position != NULL &&
           get_block_size((*position)->blk) >= size) {

        position = &(*position)->next;
    }

    new_node->next = *position;
    *position = new_node;
}

// Merge physically adjacent blocks in an address-sorted list.
void list_coalesce_nodes(list_t *l) {
    if (l == NULL) {
        return;
    }

    node_t *current = l->head;

    while (current != NULL && current->next != NULL) {
        node_t *next = current->next;

        // Inclusive addresses are adjacent when their difference is one.
        if (current->blk->end + 1 == next->blk->start) {

            // Extend the current block to absorb its neighbor.
            current->blk->end = next->blk->end;
            current->blk->pid = 0;

            // Unlink the absorbed node.
            current->next = next->next;

            // Release the absorbed block and its node.
            free(next->blk);
            node_free(next);

            // Do not advance current, allowing multiple consecutive
            // free partitions to merge into a single larger partition.
        }
        else {
            current = next;
        }
    }
}

// Compatibility wrapper for the original assignment interface.
void list_coalese_nodes(list_t *l) {
    list_coalesce_nodes(l);
}

// Remove the last node and return its memory block.
block_t *list_remove_from_back(list_t *l) {
    if (l->head == NULL) {
        return NULL;
    }

    node_t **position = &l->head;

    // Locate the last node.
    while ((*position)->next != NULL) {
        position = &(*position)->next;
    }

    node_t *last = *position;
    block_t *value = last->blk;

    *position = NULL;

    node_free(last);

    return value;
}

// Return the first block without removing it.
block_t *list_get_from_front(list_t *l) {
    if (l->head == NULL) {
        return NULL;
    }

    return l->head->blk;
}

// Remove the first node and return its memory block.
block_t *list_remove_from_front(list_t *l) {
    if (l->head == NULL) {
        return NULL;
    }

    node_t *current = l->head;
    block_t *value = current->blk;

    l->head = current->next;

    node_free(current);

    return value;
}

// Remove the node at the specified index.
block_t *list_remove_at_index(list_t *l, int index) {
    if (index < 0 || l->head == NULL) {
        return NULL;
    }

    node_t **position = &l->head;
    int i = 0;

    // Locate the requested node.
    while (*position != NULL && i < index) {
        position = &(*position)->next;
        i++;
    }

    if (*position == NULL) {
        return NULL;
    }

    // Remove the node while preserving its memory block.
    node_t *current = *position;
    block_t *value = current->blk;

    *position = current->next;

    node_free(current);

    return value;
}

// Compare two memory blocks for equality.
bool compareBlks(block_t *a, block_t *b) {
    return a->pid == b->pid &&
           a->start == b->start &&
           a->end == b->end;
}

// Determine whether a block satisfies the requested size.
bool compareSize(int size, block_t *blk) {
    return size <= get_block_size(blk);
}

// Determine whether a block belongs to the requested process.
bool comparePid(int pid, block_t *blk) {
    return pid == blk->pid;
}

// Check whether an identical memory block exists in the list.
bool list_is_in(list_t *l, block_t *value) {
    return list_get_index_of(l, value) >= 0;
}

// Return the memory block at the specified index.
block_t *list_get_elem_at(list_t *l, int index) {
    if (index < 0) {
        return NULL;
    }

    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {
        if (i == index) {
            return current->blk;
        }

        current = current->next;
        i++;
    }

    return NULL;
}

// Return the index of an identical memory block.
int list_get_index_of(list_t *l, block_t *value) {
    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {
        if (compareBlks(value, current->blk)) {
            return i;
        }

        current = current->next;
        i++;
    }

    return -1;
}

// Check whether a sufficiently large memory block exists.
bool list_is_in_by_size(list_t *l, int size) {
    return list_get_index_of_by_Size(l, size) >= 0;
}

// Check whether a memory block exists for the requested process.
bool list_is_in_by_pid(list_t *l, int pid) {
    return list_get_index_of_by_Pid(l, pid) >= 0;
}

// Locate the first block satisfying the requested size.
int list_get_index_of_by_Size(list_t *l, int size) {
    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {
        if (compareSize(size, current->blk)) {
            return i;
        }

        current = current->next;
        i++;
    }

    return -1;
}

// Locate the first memory block belonging to the requested process.
int list_get_index_of_by_Pid(list_t *l, int pid) {
    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {
        if (comparePid(pid, current->blk)) {
            return i;
        }

        current = current->next;
        i++;
    }

    return -1;
}