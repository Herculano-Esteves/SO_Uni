#ifndef CACHE_H
#define CACHE_H

#include <glib.h>

#include "utils.h"

typedef struct {
  int key;
  int metrict;
} CachePriority;

GArray* init_cache_keys();

GHashTable* init_cache_hashtable();

Message* get_from_cache(GHashTable *table, int index);

void insert_in_cache(GArray *keys, GHashTable *table, Message *input_execute, int index);

void remove_from_cache(GArray *keys, GHashTable *table, int index);

int cache_contains(GHashTable *table, int index);

#endif  // CACHE_H