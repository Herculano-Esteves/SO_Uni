#ifndef CACHE_H
#define CACHE_H

#include <glib.h>
#include <time.h>

#include "utils.h"

typedef struct {
  int key;
  time_t timestamp;
} CachePriority;

CachePriority initCachePriority();

GArray* init_cache_keys(int size);

GHashTable* init_cache_hashtable();

void load_cache(GArray* cache_keys, GHashTable* table);

MessageToServer* get_from_cache(GHashTable* table, int index, GArray* keys);

MessageToServer* get_from_database(GArray* keys, GHashTable* table, int index,
                                   int cache_sized, int update_cache);

int insert_in_cache(GArray* keys, GHashTable* table,
                    MessageToServer* input_execute, int* index, int cache_size,
                    int add_to_file);

int remove_permanently_from_database(const char* file_path, GArray* keys,
                                     GHashTable* table, int index);

void update_element_from_cache(GArray* keys, int index);

void remove_from_cache(GArray* keys, GHashTable* table, int index);

void remove_unwanted_key_from_cache(GArray* keys, GHashTable* table);

void remove_unwanted_key_from_cache_FIFO(GArray* keys, GHashTable* table);

int cache_contains(GHashTable* table, int index);

gint compare_cache_priority(gconstpointer a, gconstpointer b);

void sort_cache_by_timestamp(GArray* cache_keys);

#endif  // CACHE_H