#ifndef LIST_H
#define LIST_H

#include <stdbool.h>

// Represents a contiguous memory partition.
// Start and end addresses are inclusive.
typedef struct block {
    int pid;
    int start;
    int end;
} block_t;

// Represents a node in a singly linked list.
typedef struct node {
    block_t *blk;
    struct node *next;
} node_t;

// Represents a linked list of memory blocks.
typedef struct list {
    node_t *head;
} list_t;

// Memory allocation and cleanup.
list_t *list_alloc(void);
node_t *node_alloc(block_t *blk);
void node_free(node_t *node);
void list_free(list_t *l);

// List information and display.
void list_print(list_t *l);
int list_length(list_t *l);

// General insertion operations.
void list_add_to_back(list_t *l, block_t *blk);
void list_add_to_front(list_t *l, block_t *blk);
void list_add_at_index(list_t *l, block_t *blk, int index);

// Ordered insertion operations.
void list_add_ascending_by_address(list_t *l, block_t *blk);
void list_add_ascending_by_blocksize(list_t *l, block_t *blk);
void list_add_descending_by_blocksize(list_t *l, block_t *blk);

// Removal operations.
block_t *list_remove_from_back(list_t *l);
block_t *list_remove_from_front(list_t *l);
block_t *list_remove_at_index(list_t *l, int index);

// Membership operations.
bool list_is_in(list_t *l, block_t *blk);
bool list_is_in_by_size(list_t *l, int size);
bool list_is_in_by_pid(list_t *l, int pid);

// Element access operations.
block_t *list_get_elem_at(list_t *l, int index);
block_t *list_get_from_front(list_t *l);

// Search operations.
int list_get_index_of(list_t *l, block_t *blk);
int list_get_index_of_by_Size(list_t *l, int size);
int list_get_index_of_by_Pid(list_t *l, int pid);

// Block comparison operations.
bool compareBlks(block_t *a, block_t *b);
bool compareSize(int size, block_t *blk);
bool comparePid(int pid, block_t *blk);

// Merge physically adjacent memory partitions.
void list_coalesce_nodes(list_t *l);

// Compatibility with the original assignment interface.
void list_coalese_nodes(list_t *l);

#endif // LIST_H