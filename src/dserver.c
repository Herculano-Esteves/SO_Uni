#include "dserver.h"

#include <fcntl.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "sys/wait.h"
#include "utils.h"

int main(int argc, char *argv[]) {
  if (argc < 3) {
    write(1, "Usage: dserver <document_folder> <cache_size>\n", 47);
    return 1;
  }

  
  write(1, "-- Server started --\n", 22);
  char output[256];
  snprintf(output, 256, "[INFO] Document folder: %s\n", argv[1]);
  write(1, output, strlen(output));
  snprintf(output, 256, "[INFO] Cache size: %s\n", argv[2]);
  write(1, output, strlen(output));
  
  // create fifo for server
  if (createFifo(SERVER_FIFO_PATH) != 0) {
    printf("Error creating fifo\n");
    return 1;
  }
  
  int fds_read_server[2];
  pipe(fds_read_server);
  
  // Start reader process (dclient -> dserver/reader)
  if (fork() == 0) {
    // close unused pipe end
    close(fds_read_server[0]);

    // open fifo for client
    int fifo_fd = openFifo(SERVER_FIFO_PATH, O_RDONLY);
    if (fifo_fd < 0) {
      printf("Error opening fifo\n");
      return 1;
    }
    
    // read and loop parameters
    int loop = 1;
    while (loop) {
      Message input = initMessage();
      if ((read(fifo_fd, &input, sizeof(Message))) == sizeof(Message)) {
        
        //write(1, "\n-- Received request --\n", 24);
        // send to pipe to execute
        write(fds_read_server[1], &input, sizeof(Message));
        
        // close condition
        if(input.state == STATE_CLOSE) {
          loop = 0;
        }
      }
    }
    
    // close fifo
    close(fifo_fd);
    if(unlink(SERVER_FIFO_PATH) < 0){
      printf("Error unlinking fifo\n");
      return 1;
    }
    write(1, "Son is shutting down\n", 22);
    close(fifo_fd);
    close(fds_read_server[1]);
    
    _exit(0);
  }

  int fds_execution_server[2];
  pipe(fds_execution_server);
  
  // Start database and execution prosses (dserver/parent -> dserver/database | dserver/database -> dclient | dserver/database -> dserver/parent)
  if(fork() == 0){
    // close unused pipe end
    close(fds_read_server[0]);
    close(fds_execution_server[1]);

    int cache_size = atoi(argv[2]);
    GHashTable *data = g_hash_table_new_full(g_int_hash, g_int_equal, g_free, g_free);
    GArray *cache_keys = g_array_new(FALSE, FALSE, sizeof(CachePriority));


    int index = 1;
    int loop = 1;
    while(loop){
      
      GArray* query = createQuery();

      Message input = initMessage();
      input.state = STATE_MORE;
      while(input.state == STATE_MORE){
        if ((read(fds_execution_server[0], &input, sizeof(Message))) > 0){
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
          Message *new_msg = g_new0(Message, 1);
          *new_msg = input_execute;
          int *key_ptr = g_new(int, 1);
          *key_ptr = index;
          g_hash_table_insert(data, key_ptr, new_msg);
          // adds to cache keys
          CachePriority cache;
          cache.key = index;
          g_array_append_val(cache_keys, cache);

          char logbuf[5];
          snprintf(logbuf, sizeof(logbuf), "%d", index++);
          strcpy(input_execute.title, logbuf);
        }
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
        }
        if (strncmp(input_execute.command, "-d", 2) == 0){
          if (input_execute.title[0] == '\0') {
            strcpy(input_execute.title, "Usage: dclient -d <key>");
          } else {
            int *key_ptr = g_new(int, 1);
            *key_ptr = atoi(input_execute.title);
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

              strcpy(input_execute.title, "Was removed");
            } else strcpy(input_execute.title, "Cache is empty");
          }
        }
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
        }
        if(strncmp(input_execute.command, "-s", 2) == 0){
          if (input_execute.title[0] == '\0') {
            strcpy(input_execute.title, "Usage: dclient -s <word>");
          } else {
            int count_files = 0;

            for (int i = 0; i < cache_keys->len; i++) {
              CachePriority cache = g_array_index(cache_keys, CachePriority, i);
              
              if (g_hash_table_contains(data, &(cache.key))) {
                Message *temp = g_hash_table_lookup(data, &(cache.key));
                
                if (temp != NULL) {
                  char str1[300];
                  snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp->path);
                  
                  int count = count_lines_with_word_exec(input_execute.authors, str1);
                  if (count > 0) {
                      count_files++;
                  }
                }
              }
            }
            char buf[50];
            int len = snprintf(buf, sizeof(buf), "Count: %d", count_files);
            strcpy(input_execute.title, buf);
            write(STDOUT_FILENO, buf, len);
          }
        }
        
        // open client fifo
        char client_fifo_name[50];
        sprintf(client_fifo_name, CLIENT "_%d", input_execute.pid);
        int fd_client = openFifo(client_fifo_name, O_WRONLY);
  
        // temporary answer to client
        write(fd_client, &input_execute, sizeof(Message));
        
        close(fd_client);
      }
      Message input_empty = initMessage();
      input_empty.state = STATE_EMPTY_PROCESS;
      write(fds_read_server[1], &input_empty, sizeof(Message));
    }
    close(fds_read_server[1]);
    close(fds_execution_server[0]);
    g_hash_table_destroy(data);
    g_array_free(cache_keys, TRUE);
    _exit(0);
  }

  // parent process (dserver/reader -> dserver/parent | dserver/parent -> dserver/database | dserver/database -> dserver/parent)
  // close unused pipe end
  close(fds_read_server[1]);
  close(fds_execution_server[0]);
    
  GArray* query = createQuery();
  
  int loop = 1;
  int query_control = 1;
  while (loop) {
    // INPUTS
    Message input = initMessage();
    if ((read(fds_read_server[0], &input, sizeof(Message))) > 0) {
      if(input.state == STATE_CLOSE) {
        printf("Server is shuting down\n");
        loop = 0;
      }
      if(input.state == STATE_EMPTY_PROCESS){
        query_control = 1;
      } else {
        printf("Adicionado a query: PID: %d, Command: %s\n", input.pid, input.command);
        // add to query
        addToQuery(query,input);
      }
    }

    // QUERIES
    if(query->len > 0 && query_control) {
      query_control = 0;
      printf("QUERIES a ir fazer: %d\n",query->len);
      for(int i = 0; i < query->len; i++){
        Message input_execute = g_array_index(query, Message, i);
        if(i + 1 < query->len && input_execute.state != STATE_CLOSE) input_execute.state = STATE_MORE;
        else input_execute.state = STATE_LAST;
        write(fds_execution_server[1], &input_execute, sizeof(Message));
      }
      printf("QUERIES feitas\n");
      clearQuery(query);
    }
  }
  
  close(fds_execution_server[1]);
  close(fds_read_server[0]);
  
  wait(NULL);
  wait(NULL);
  
  return 0;
}










int input_file(char *base_path) {
  write(1, "Enter file name:\n", 18);
  char filename[64] = {0};
  read(0, filename, sizeof(filename));
  
  char *newline = strchr(filename, '\n');
  if (newline) *newline = '\0';

  char filepath[256];
  snprintf(filepath, sizeof(filepath), "%s/%s", base_path, filename);
  
  return open_file(filepath);
}

int index_file(GHashTable *data, char *filename) {
  int fd = open_file(filename);
  if (fd < 0) {
    return -1;
  }

  int index = g_hash_table_size(data);
  char *filename_copy = strdup(filename);
  g_hash_table_insert(data, GINT_TO_POINTER(index), filename_copy);

  return index;
}

int open_file(char *filename) {
  int fd = open(filename, O_RDONLY);

  if (fd < 0) {
    char output[256];
    snprintf(output, sizeof(output), "Error opening file %s\n", filename);
    write(2, output, strlen(output));
    return -1;
  }

  return fd;
}
