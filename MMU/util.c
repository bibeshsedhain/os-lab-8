#include <stdio.h>
#include <stdlib.h>

#include "util.h"

// Read the initial memory size and simulation requests.
void parse_file(FILE *f, int input[][2],
                int *n, int *PARTITION_SIZE) {

    // Validate the initial memory partition.
    if (fscanf(f, "%d", PARTITION_SIZE) != 1 ||
        *PARTITION_SIZE <= 0) {

        fprintf(stderr, "Error: Invalid partition size\n");
        exit(EXIT_FAILURE);
    }

    printf("PARTITION_SIZE = %d\n", *PARTITION_SIZE);

    // Read complete PID and block-size pairs.
    // Stop before exceeding the input array's capacity.
    while (*n < MAX_INPUT_REQUESTS &&
           fscanf(f, "%d %d",
                  &input[*n][0],
                  &input[*n][1]) == 2) {

        (*n)++;
    }
}