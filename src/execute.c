#include "execute.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "sys/wait.h"
#include "file.h"

void executeProgram(char *argv[], int fds_execution_server, int fds_read_server){

//test

FileInfo file = initFileInfo();

write_FileInfo_to_file("tmp/data.out", &file);
fileinfo_to_string(&file);
char *filetemp1 = fileinfo_to_string(&file);
write(1,filetemp1, strlen(filetemp1));
free(filetemp1);



read_FileInfo_from_file("tmp/data.out", &file);
filetemp1 = fileinfo_to_string(&file);
write(1,filetemp1, strlen(filetemp1));
free(filetemp1);



//test


  printf("PID: %d\n", getpid());
  int cache_size = atoi(argv[2]);
  GHashTable *data = g_hash_table_new_full(g_int_hash, g_int_equal, g_free, g_free);
  GArray *cache_keys = g_array_new(FALSE, FALSE, sizeof(CachePriority));

  int index = 1;
  int loop = 1;
  while(loop){
    
    GArray* query = createQuery();

    Message input = initMessage();
    input.state = STATE_MORE;
    int output_needed = 1;
    while(input.state == STATE_MORE){
      if ((read(fds_execution_server, &input, sizeof(Message))) > 0){
        addToQuery(query,input);
      }
      if(input.state == STATE_CLOSE) {
        strcpy(input.title, "Server is shutting down");
        loop = 0;
      }
    }

    for(int i = 0; i < query->len; i++){
      Message input_execute = g_array_index(query, Message, i);
      
      if(strncmp(input_execute.command, "-a", 2) == 0) {
        task_a(index, &input_execute, data, cache_keys);
        index++;
      } else
      if (strncmp(input_execute.command, "-c", 2) == 0){
        if (input_execute.title[0] == '\0') {
          strcpy(input_execute.title, "Usage: dclient -c <key>");
        } else {
          int *key_ptr = g_new(int, 1);
          *key_ptr = atoi(input_execute.title);
          if (g_hash_table_contains(data,key_ptr)) {
            Message *temp = g_hash_table_lookup(data, key_ptr);
            strcpy(input_execute.title, temp->title);
            strcpy(input_execute.authors, temp->authors);
            strcpy(input_execute.year, temp->year);
            strcpy(input_execute.path, temp->path);
          } else strcpy(input_execute.title, "Cache is empty");
          g_free(key_ptr);
        }
      } else
      if (strncmp(input_execute.command, "-d", 2) == 0){
        task_d(&input_execute, data, cache_keys);
      } else
      if(strncmp(input_execute.command, "-l", 2) == 0){
        if (input_execute.title[0] == '\0' || input_execute.authors[0] == '\0') {
          strcpy(input_execute.title, "Usage: dclient -l <key_not_zero> <word>");
        } else {
          int *key_ptr = g_new(int, 1);
          *key_ptr = atoi(input_execute.title);
          if (g_hash_table_contains(data,key_ptr)) {
            Message *temp = g_hash_table_lookup(data, key_ptr);
            char str1[300];
            snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp->path);
            int count = count_lines_with_word_exec(input_execute.authors,str1);
            char logbuf[20];
            snprintf(logbuf, sizeof(logbuf), "%d", count);
            write(1, logbuf, strlen(logbuf));
            strcpy(input_execute.title, logbuf);
          } else if(*key_ptr != 0) strcpy(input_execute.title, "Cache is empty");
          else strcpy(input_execute.title, "Key is invalid");
          g_free(key_ptr);
        }
      } else
      if(strncmp(input_execute.command, "-s", 2) == 0){
        if (input_execute.title[0] == '\0') {
          strcpy(input_execute.title, "Usage: dclient -s <word>");
        } else {
          GArray *numbers = g_array_new(FALSE, FALSE, sizeof(int));

          for (int i = 0; i < cache_keys->len; i++) {
            CachePriority cache = g_array_index(cache_keys, CachePriority, i);
            
            if (g_hash_table_contains(data, &(cache.key))) {
              Message *temp = g_hash_table_lookup(data, &(cache.key));
              
              if (temp != NULL) {
                char str1[300];
                snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp->path);
                
                int count = count_lines_with_word_exec(input_execute.authors, str1);
                if (count > 0) {
                    g_array_append_val(numbers,cache.key);
                }
              }
            }
          }
          // open client fifo
          char client_fifo_name[50];
          sprintf(client_fifo_name, CLIENT "_%d", input_execute.pid);
          int fd_client = openFifo(client_fifo_name, O_WRONLY);

          // temporary answer to client
          char *mensagem_temp = garray_to_string(numbers);
          char *original_pointer = mensagem_temp;
          write(1,mensagem_temp, strlen(mensagem_temp));
          output_needed = 0;
          Message new;
          size_t len = strlen(mensagem_temp);
          size_t written = 0;
      
          while (written < len) {
            new = initMessage();
            new.state = STATE_MORE;
            size_t to_write;
            if (len - written > 200) {
                to_write = 200;
            } else {
                to_write = len - written;
                new.state = STATE_LAST;
                output_needed = 0;
            }
            strncpy(new.title, mensagem_temp + written, to_write);
            new.title[to_write] = '\0';
            write(fd_client, &new, sizeof(Message));
            written += to_write;
          }

          close(fd_client);
          free(original_pointer);
        }
      }
      if(output_needed){
        // open client fifo
        char client_fifo_name[50];
        sprintf(client_fifo_name, CLIENT "_%d", input_execute.pid);
        int fd_client = openFifo(client_fifo_name, O_WRONLY);
        input_execute.state = STATE_LAST;
        // temporary answer to client
        write(fd_client, &input_execute, sizeof(Message));
        
        close(fd_client);
      }
    }
    Message input_empty = initMessage();
    input_empty.state = STATE_EMPTY_PROCESS;
    write(fds_read_server, &input_empty, sizeof(Message));
  }
  g_hash_table_destroy(data);
  g_array_free(cache_keys, TRUE);
}


void task_a(int index, Message *input_execute, GHashTable *data, GArray *cache_keys){
  // alocate message
  Message *new_msg = g_new0(Message, 1);
  memcpy(new_msg, input_execute, sizeof(Message));
  // alocate key
  int *key_ptr = g_new(int, 1);
  *key_ptr = index;

  // insert in hashtable
  g_hash_table_insert(data, key_ptr, new_msg);
  
  // adds to cache keys
  CachePriority cache;
  cache.key = index;
  g_array_append_val(cache_keys, cache);

  // write to file
  add_MetaInfo_to_file(index, input_execute);

  // test
  MetaInfo meta = initMetaInfo();

  int pos = 1;
  while(meta.index != index && read_MetaInfo_from_file("tmp/data.out", &meta, pos++) == 0);
  
  char *tempChar = metainfo_to_string(&meta);
  write(1, tempChar, strlen(tempChar));
  // test
  
  char logbuf[5];
  snprintf(logbuf, sizeof(logbuf), "%d", index);
  strcpy(input_execute->title, logbuf);
}

void task_d(Message *input_execute, GHashTable *data, GArray *cache_keys){
  if (input_execute->title[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -d <key>");
  } else {
    int *key_ptr = g_new(int, 1);
    *key_ptr = atoi(input_execute->title);
    if (g_hash_table_contains(data,key_ptr)) {
      g_hash_table_remove(data, key_ptr);

      // remove from cache keys
      for (int i = 0; i < cache_keys->len; i++) {
        CachePriority item = g_array_index(cache_keys, CachePriority, i);
        if (item.key == *key_ptr) {
            g_array_remove_index(cache_keys, i);
            break;
        }
      }

      remove_MetaInfo_to_file(*key_ptr);

      strcpy(input_execute->title, "Was removed");
    } else strcpy(input_execute->title, "Cache is empty");
  }
}

char* garray_to_string(GArray* array) {
  // Calculate the length of the string we will need
  int len = 2;  // for the '[' and ']'
  for (guint i = 0; i < array->len; i++) {
      len += snprintf(NULL, 0, "%d", g_array_index(array, int, i));  // Get the length of each integer as a string
      if (i < array->len - 1) {
          len += 2;  // Account for the comma and space between numbers
      }
  }

  // Allocate memory for the string
  char* result = (char*)malloc(len + 1);  // +1 for the null terminator
  if (!result) {
      return NULL;  // Return NULL if memory allocation fails
  }

  // Start the string with the opening bracket
  char* ptr = result;
  ptr += sprintf(ptr, "[");

  // Add each number from the GArray to the string
  for (guint i = 0; i < array->len; i++) {
      ptr += sprintf(ptr, "%d", g_array_index(array, int, i));
      if (i < array->len - 1) {
          ptr += sprintf(ptr, ", ");  // Add the comma and space between elements
      }
  }

  // End the string with the closing bracket
  sprintf(ptr, "]");

  return result;
}