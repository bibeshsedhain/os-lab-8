#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>

// Maximum number of requests supported by the simulation.
#define MAX_INPUT_REQUESTS 200

// Read the initial partition size and simulation requests.
void parse_file(FILE *f, int input[][2],
                int *n, int *PARTITION_SIZE);

#endif // UTIL_H