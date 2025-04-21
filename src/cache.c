#include "cache.h"
#include "file.h"

CachePriority initCachePriority(){
  CachePriority cache;
  cache.key = -1;
  cache.timestamp = time(NULL);
  return cache;
}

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

Message* get_from_database(GArray *keys, GHashTable *table, int index, int cache_sized, int update_cache){
  if(index <= 0) return NULL;
  if(cache_contains(table, index)){
    return get_from_cache(table, index);
  }
  int pos = get_pos_from_file("tmp/data.out", index);
  if(pos > 0){
    Message *temp = g_new0(Message, 1);
    MetaInfo meta = initMetaInfo();
    read_MetaInfo_from_file("tmp/data.out", &meta, pos);
    temp = metainfo_to_message(&meta);
    if(update_cache) insert_in_cache(keys, table, temp, index, cache_sized, 0);
    return temp;
  }
  return NULL;
}

void insert_in_cache(GArray *keys, GHashTable *table, Message *input_execute, int index, int cache_size, int add_to_file){

  if(cache_size == keys->len){
    remove_unwanted_key_from_cache(keys, table);
  }

  // alocate message
  Message *new_msg = g_new0(Message, 1);
  memcpy(new_msg, input_execute, sizeof(Message));
  // alocate key
  int *key_ptr = g_new(int, 1);
  *key_ptr = index;

  // insert in hashtable
  g_hash_table_insert(table, key_ptr, new_msg);
  // insert keys to cache
  CachePriority cache = initCachePriority();
  cache.key = index;
  g_array_append_val(keys, cache);


  // FILE MANAGEMENT
  if(add_to_file){
    add_MetaInfo_to_file(index, input_execute);
  }
}

int remove_permanently_from_cache(GArray *keys, GHashTable *table, int index){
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
  return remove_MetaInfo_to_file(index);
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

void remove_unwanted_key_from_cache(GArray *keys, GHashTable *table){
  CachePriority cache = g_array_index(keys, CachePriority, 0);
  int key_to_remove = cache.key;
  for(int i = 1; i < keys->len; i++){
    CachePriority item = g_array_index(keys, CachePriority, i);
    if(cache.timestamp > item.timestamp){
      cache = item;
      key_to_remove = cache.key;
    }
  }
  remove_from_cache(keys, table, key_to_remove);
}

int cache_contains(GHashTable *table, int index){
  int *key_ptr = g_new(int, 1);
  *key_ptr = index;
  int answer = g_hash_table_contains(table,key_ptr);
  g_free(key_ptr);
  if(answer) return 1;
  return 0;
}