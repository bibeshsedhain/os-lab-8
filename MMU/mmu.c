
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "list.h"
#include "util.h"

void TOUPPER(char *arr) {
    for (int i = 0; i < strlen(arr); i++) {
        arr[i] = toupper(arr[i]);
    }
}

void get_input(char *args[], int input[][2], int *n, int *size, int *policy) {
    FILE *input_file = fopen(args[1], "r");

    if (!input_file) {
        fprintf(stderr, "Error: Invalid filepath\n");
        fflush(stdout);
        exit(0);
    }

    parse_file(input_file, input, n, size);
    fclose(input_file);

    TOUPPER(args[2]);

    if (strcmp(args[2], "-F") == 0 ||
        strcmp(args[2], "-FIFO") == 0) {
        *policy = 1;
    }
    else if (strcmp(args[2], "-B") == 0 ||
             strcmp(args[2], "-BESTFIT") == 0) {
        *policy = 2;
    }
    else if (strcmp(args[2], "-W") == 0 ||
             strcmp(args[2], "-WORSTFIT") == 0) {
        *policy = 3;
    }
    else {
        printf("usage: ./mmu <input file> -{F | B | W }\n");
        exit(1);
    }
}

// Insert a free block based on the selected policy
static void add_free_block(list_t *freelist, block_t *blk, int policy) {
    if (policy == 1) {
        list_add_to_back(freelist, blk);
    }
    else if (policy == 2) {
        list_add_ascending_by_blocksize(freelist, blk);
    }
    else {
        list_add_descending_by_blocksize(freelist, blk);
    }
}

// Allocate memory to a process
void allocate_memory(list_t *freelist, list_t *alloclist,
                     int pid, int blocksize, int policy) {

    int index = list_get_index_of_by_Size(freelist, blocksize);

    if (index < 0 || blocksize <= 0) {
        printf("Error: Not Enough Memory\n");
        return;
    }

    // Remove the selected free block
    block_t *blk = list_remove_at_index(freelist, index);

    int original_end = blk->end;

    // Allocate only the requested amount
    blk->pid = pid;
    blk->end = blk->start + blocksize - 1;

    // Maintain allocated blocks in ascending address order
    list_add_ascending_by_address(alloclist, blk);

    // Return remaining memory to the free list
    if (blk->end < original_end) {
        block_t *fragment = malloc(sizeof(block_t));

        if (fragment == NULL) {
            perror("malloc");
            exit(EXIT_FAILURE);
        }

        fragment->pid = 0;
        fragment->start = blk->end + 1;
        fragment->end = original_end;

        add_free_block(freelist, fragment, policy);
    }
}

// Deallocate memory belonging to a process
void deallocate_memory(list_t *alloclist, list_t *freelist,
                       int pid, int policy) {

    int index = list_get_index_of_by_Pid(alloclist, pid);

    if (index < 0) {
        printf("Error: Can't locate Memory Used by PID:%d\n", pid);
        return;
    }

    block_t *blk = list_remove_at_index(alloclist, index);

    blk->pid = 0;

    // Return memory according to allocation policy
    add_free_block(freelist, blk, policy);
}

// Coalesce physically adjacent free memory partitions.
list_t *coalesce_memory(list_t *list) {
    if (list == NULL || list->head == NULL) {
        return list;
    }

    node_t *sorted = NULL;

    // Sort existing nodes in ascending physical address order.
    while (list->head != NULL) {
        node_t *current = list->head;
        list->head = current->next;

        node_t **position = &sorted;

        while (*position != NULL &&
               (*position)->blk->start <= current->blk->start) {
            position = &(*position)->next;
        }

        current->next = *position;
        *position = current;
    }

    list->head = sorted;

    // Merge adjacent partitions into larger contiguous blocks.
    list_coalesce_nodes(list);

    return list;
}

// Compatibility wrapper for the original starter-code interface.
list_t *coalese_memory(list_t *list) {
    return coalesce_memory(list);
}
void print_list(list_t *list, char *message) {
    node_t *current = list->head;
    block_t *blk;
    int i = 0;

    printf("%s:\n", message);

    while (current != NULL) {
        blk = current->blk;

        printf("Block %d:\t START: %d\t END: %d",
               i, blk->start, blk->end);

        if (blk->pid != 0) {
            printf("\t PID: %d\n", blk->pid);
        }
        else {
            printf("\n");
        }

        current = current->next;
        i++;
    }
}

/* DO NOT MODIFY */
int main(int argc, char *argv[]) {
    int PARTITION_SIZE, inputdata[200][2], N = 0, Memory_Mgt_Policy;

    list_t *FREE_LIST = list_alloc();
    list_t *ALLOC_LIST = list_alloc();

    int i;

    if (argc != 3) {
        printf("usage: ./mmu <input file> -{F | B | W }  \n(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
        exit(1);
    }

    get_input(argv, inputdata, &N, &PARTITION_SIZE, &Memory_Mgt_Policy);

    block_t *partition = malloc(sizeof(block_t));
    partition->pid = 0;
    partition->start = 0;
    partition->end = PARTITION_SIZE + partition->start - 1;

    list_add_to_front(FREE_LIST, partition);

    for (i = 0; i < N; i++) {
        printf("************************\n");

        if (inputdata[i][0] != -99999 && inputdata[i][0] > 0) {
            printf("ALLOCATE: %d FROM PID: %d\n",
                   inputdata[i][1], inputdata[i][0]);

            allocate_memory(FREE_LIST, ALLOC_LIST,
                            inputdata[i][0], inputdata[i][1],
                            Memory_Mgt_Policy);
        }
        else if (inputdata[i][0] != -99999 && inputdata[i][0] < 0) {
            printf("DEALLOCATE MEM: PID %d\n", abs(inputdata[i][0]));

            deallocate_memory(ALLOC_LIST, FREE_LIST,
                              abs(inputdata[i][0]),
                              Memory_Mgt_Policy);
        }
        else {
            printf("COALESCE/COMPACT\n");
            FREE_LIST = coalese_memory(FREE_LIST);
        }

        printf("************************\n");

        print_list(FREE_LIST, "Free Memory");
        print_list(ALLOC_LIST, "\nAllocated Memory");

        printf("\n\n");
    }

    list_free(FREE_LIST);
    list_free(ALLOC_LIST);

    return 0;
}
