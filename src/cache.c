#include "cache.h"

#include "file.h"

CachePriority initCachePriority() {
  CachePriority cache;
  cache.key = -1;
  cache.timestamp = time(NULL);
  return cache;
}

GArray* init_cache_keys(int size) {
  GArray* cache_keys = g_array_new(FALSE, FALSE, sizeof(CachePriority));
  return cache_keys;
}

GHashTable* init_cache_hashtable() {
  GHashTable* hashtable =
      g_hash_table_new_full(g_int_hash, g_int_equal, g_free, g_free);
  return hashtable;
}

void load_cache(GArray* cache_keys, GHashTable* table) {
  for (int i = 0; i < cache_keys->len; i++) {
    int index = g_array_index(cache_keys, CachePriority, i).key;
    g_free(get_from_database(cache_keys, table, index, 0, 1));
  }
}

MessageToServer* get_from_cache(GHashTable* table, int index, GArray* keys) {
  MessageToServer* r = g_new(MessageToServer, 1);
  MessageToServer* temp = g_hash_table_lookup(table, &index);
  update_element_from_cache(keys, index);
  *r = *temp;
  return r;
}

MessageToServer* get_from_database(GArray* keys, GHashTable* table, int index,
                                   int cache_sized, int update_cache) {
  if (index <= 0) return NULL;
  if (cache_contains(table, index)) {
    return get_from_cache(table, index, keys);
  }
  MessageToServer* temp = g_new0(MessageToServer, 1);
  MetaInfo meta = find_metainfo_from_file(PATH_TO_WRITE, index);
  if (meta.index == -1)
    temp = NULL;
  else {
    temp = metainfo_to_message(&meta);
    if (update_cache)
      insert_in_cache(keys, table, temp, &index, cache_sized, 0);
  }
  return temp;
}

int insert_in_cache(GArray* keys, GHashTable* table,
                    MessageToServer* input_execute, int* index, int cache_size,
                    int add_to_file) {
  if (cache_size == keys->len && cache_size != 0) {
    remove_unwanted_key_from_cache(keys, table);
    // FIFO
    //remove_unwanted_key_from_cache_FIFO(keys, table);
  }

  // alocate message
  MessageToServer* new_msg = g_new0(MessageToServer, 1);
  memcpy(new_msg, input_execute, sizeof(MessageToServer));
  // alocate key

  // FILE MANAGEMENT
  int new_pos;
  if (add_to_file) {
    new_pos =
        write_message_to_file_with_index(PATH_TO_WRITE, input_execute, index);
  } else
    new_pos = *index;

  // alocate key
  int* key_ptr = g_new(int, 1);
  *key_ptr = new_pos;

  // insert in hashtable
  g_hash_table_insert(table, key_ptr, new_msg);
  // insert keys to cache
  if (cache_size != 0) {
    CachePriority cache = initCachePriority();
    cache.key = new_pos;
    g_array_append_val(keys, cache);
  }

  return new_pos;
}

int remove_permanently_from_database(const char* file_path, GArray* keys,
                                     GHashTable* table, int index) {
  g_hash_table_remove(table, &index);

  // remove from cache keys
  for (int i = 0; i < keys->len; i++) {
    CachePriority item = g_array_index(keys, CachePriority, i);
    if (item.key == index) {
      g_array_remove_index(keys, i);
      break;
    }
  }
  return remove_metainfo_from_file(file_path, index);
}

void update_element_from_cache(GArray* keys, int index) {
  for (int i = 0; i < keys->len; i++) {
    CachePriority item = g_array_index(keys, CachePriority, i);
    if (item.key == index) {
      item.timestamp = time(NULL);
      g_array_index(keys, CachePriority, i) = item;
      break;
    }
  }
}

void remove_from_cache(GArray* keys, GHashTable* table, int index) {
  g_hash_table_remove(table, &index);

  // remove from cache keys
  for (int i = 0; i < keys->len; i++) {
    CachePriority item = g_array_index(keys, CachePriority, i);
    if (item.key == index) {
      g_array_remove_index(keys, i);
      break;
    }
  }
}

void remove_unwanted_key_from_cache(GArray* keys, GHashTable* table) {
  CachePriority cache = g_array_index(keys, CachePriority, 0);
  int key_to_remove = cache.key;
  for (int i = 1; i < keys->len; i++) {
    CachePriority item = g_array_index(keys, CachePriority, i);
    if (cache.timestamp > item.timestamp) {
      cache = item;
      key_to_remove = cache.key;
    }
  }
  remove_from_cache(keys, table, key_to_remove);
}


// FIFO TO TEST CACHE
void remove_unwanted_key_from_cache_FIFO(GArray* keys, GHashTable* table){
  CachePriority cache = g_array_index(keys, CachePriority, 0);
  int key_to_remove = cache.key;
  g_hash_table_remove(table, &key_to_remove);
  g_array_remove_index(keys, 0);
}

int cache_contains(GHashTable* table, int index) {
  if (g_hash_table_contains(table, &index)) return 1;
  return 0;
}

gint compare_cache_priority(gconstpointer a, gconstpointer b) {
  const CachePriority* cp1 = (const CachePriority*)a;
  const CachePriority* cp2 = (const CachePriority*)b;

  if (cp1->timestamp > cp2->timestamp)
    return -1;
  else
    return 1;
}

void sort_cache_by_timestamp(GArray* cache_keys) {
  g_array_sort(cache_keys, compare_cache_priority);
}
