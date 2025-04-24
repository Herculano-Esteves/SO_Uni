#ifndef EXECUTE_H
#define EXECUTE_H

#include <glib.h>

#include "utils.h"

void executeProgram(
    char *argv[], int fds_execution_server, int fds_read_server
);

char *garray_to_string(GArray *array);

void task_a(
    int *index, Message *input_execute, GHashTable *data, GArray *cache_keys,
    int cache_size
);

void task_c(
    Message *input_execute, GHashTable *data, GArray *cache_keys,
    int cached_size
);

void task_d(Message *input_execute, GHashTable *data, GArray *cache_keys);

void task_l(
    Message *input_execute, GHashTable *data, char *argv[], GArray *cache_keys,
    int cached_size
);

void task_s(
    Message *input_execute, GHashTable *data, GArray *cache_keys, char *argv[],
    int *output_needed, int cache_size, int index
);

#endif  // EXECUTE_H
