#include "cache.h"


GArray* init_cache_keys(){
  GArray *cache_keys = g_array_new(FALSE, FALSE, sizeof(CachePriority));
  return cache_keys;
}

GHashTable* init_cache_hashtable(){
  GHashTable *hashtable = g_hash_table_new_full(g_int_hash, g_int_equal, g_free, g_free);
  return hashtable;
}

Message* get_from_cache(GHashTable *table, int index){
  int *key_ptr = g_new(int, 1);
  *key_ptr = index;
  Message *temp = g_hash_table_lookup(table, key_ptr);
  g_free(key_ptr);
  return temp;
}

void insert_in_cache(GArray *keys, GHashTable *table, Message *input_execute, int index){
    // alocate message
    Message *new_msg = g_new0(Message, 1);
    memcpy(new_msg, input_execute, sizeof(Message));
    // alocate key
    int *key_ptr = g_new(int, 1);
    *key_ptr = index;

    // insert in hashtable
    g_hash_table_insert(table, key_ptr, new_msg);
    // insert keys to cache
    CachePriority cache;
    cache.key = index;
    cache.metrict = 0;
    g_array_append_val(keys, cache);
}

void remove_from_cache(GArray *keys, GHashTable *table, int index){
  int *key_ptr = g_new(int, 1);
  *key_ptr = index;
  g_hash_table_remove(table, key_ptr);

  // remove from cache keys
  for (int i = 0; i < keys->len; i++) {
    CachePriority item = g_array_index(keys, CachePriority, i);
    if (item.key == index) {
        g_array_remove_index(keys, i);
        break;
    }
  }
  g_free(key_ptr);
}

int cache_contains(GHashTable *table, int index){
  int *key_ptr = g_new(int, 1);
  *key_ptr = index;
  int answer = g_hash_table_contains(table,key_ptr);
  g_free(key_ptr);
  if(answer) return 1;
  return 0;
}