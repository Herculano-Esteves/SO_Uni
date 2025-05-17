#ifndef EXECUTE_H
#define EXECUTE_H

#include <glib.h>

#include "utils.h"

void executeProgram(char* argv[], int fds_execution_server[2],
                    int fds_read_server);

void task_a(int* index, MessageToServer* input_execute, GHashTable* data,
            GArray* cache_keys, int cache_size, char* path_files);

void task_c(MessageToServer* input_execute, GHashTable* data,
            GArray* cache_keys, int cached_size);

void task_d(MessageToServer* input_execute, GHashTable* data,
            GArray* cache_keys);

void task_l(MessageToServer* input_execute, GHashTable* data, char* argv[],
            GArray* cache_keys, int cached_size);

void task_s(MessageToServer* input_execute, GHashTable* data,
            GArray* cache_keys, char* argv[], int* output_needed,
            int cache_size, int index);

#endif  // EXECUTE_H
