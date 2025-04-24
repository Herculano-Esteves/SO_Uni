#include "execute.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "cache.h"
#include "file.h"

void executeProgram(
    char *argv[], int fds_execution_server, int fds_read_server
) {
  ServerCache server_cache = initServerCache();

  load_server(&server_cache);

  //test

  FileInfo file = initFileInfo();

  read_FileInfo_from_file(PATH_TO_WRITE, &file, 1);
  char *filetemp1 = fileinfo_to_string(&file);
  write(1, filetemp1, strlen(filetemp1));
  g_free(filetemp1);

  //test

  printf("PID: %d\n", getpid());
  int cache_size = atoi(argv[2]);

  GHashTable *data = init_cache_hashtable();
  GArray *cache_keys = init_cache_keys();

  int index = server_cache.prevIndex;
  int loop = 1;
  while (loop) {
    GArray *query = createQuery();

    Message input = initMessage();
    input.state = STATE_MORE;
    while (input.state == STATE_MORE) {
      if ((read(fds_execution_server, &input, sizeof(Message))) > 0) {
        if (input.state == STATE_CLOSE) {
          strcpy(input.title, "Server is shutting down");
          loop = 0;
        }
        addToQuery(query, input);
      }
    }

    for (int i = 0; i < query->len; i++) {
      int output_needed = 1;
      Message input_execute = g_array_index(query, Message, i);

      if (strncmp(input_execute.command, "-a", 2) == 0) {
        task_a(&index, &input_execute, data, cache_keys, cache_size);
      } else if (strncmp(input_execute.command, "-c", 2) == 0) {
        task_c(&input_execute, data, cache_keys, cache_size);
        print_CachePriority_garray(cache_keys);
      } else if (strncmp(input_execute.command, "-d", 2) == 0) {
        task_d(&input_execute, data, cache_keys);
      } else if (strncmp(input_execute.command, "-l", 2) == 0) {
        task_l(&input_execute, data, argv, cache_keys, cache_size);
      } else if (strncmp(input_execute.command, "-s", 2) == 0) {
        task_s(
            &input_execute, data, cache_keys, argv, &output_needed, cache_size,
            index
        );
      }
      if (output_needed) {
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

    g_array_free(query, TRUE);
    if (loop) {
      Message input_empty = initMessage();
      input_empty.state = STATE_EMPTY_PROCESS;
      write(fds_read_server, &input_empty, sizeof(Message));
    }
  }

  server_cache.prevIndex = index;
  save_server(&server_cache);
  g_hash_table_destroy(data);
  g_array_free(cache_keys, TRUE);
}

void task_a(
    int *index, Message *input_execute, GHashTable *data, GArray *cache_keys,
    int cache_size
) {
  int new_pos =
      insert_in_cache(cache_keys, data, input_execute, index, cache_size, 1);

  // test
  MetaInfo meta = initMetaInfo();

  meta = find_metainfo_from_file(PATH_TO_WRITE, new_pos);

  char *tempChar = metainfo_to_string(&meta);
  write(1, tempChar, strlen(tempChar));
  g_free(tempChar);
  // test

  char logbuf[25];
  snprintf(logbuf, sizeof(logbuf), "Document %d indexed", new_pos);
  strcpy(input_execute->title, logbuf);
}

void task_c(
    Message *input_execute, GHashTable *data, GArray *cache_keys,
    int cached_size
) {
  if (input_execute->title[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -c <key>");
  } else {
    int key = atoi(input_execute->title);
    Message *temp = get_from_database(cache_keys, data, key, cached_size, 1);
    if (temp != NULL) {
      strcpy(input_execute->title, temp->title);
      strcpy(input_execute->authors, temp->authors);
      strcpy(input_execute->year, temp->year);
      strcpy(input_execute->path, temp->path);
    } else
      strcpy(input_execute->title, "Index is empty");
    g_free(temp);
  }
}

void task_d(Message *input_execute, GHashTable *data, GArray *cache_keys) {
  if (input_execute->title[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -d <key>");
  } else {
    int key = atoi(input_execute->title);
    if (remove_permanently_from_database(
            PATH_TO_WRITE, cache_keys, data, key
        )) {
      char logbuf[28];
      snprintf(logbuf, sizeof(logbuf), "Index entry %d deleted", key);
      strcpy(input_execute->title, logbuf);
    } else
      strcpy(input_execute->title, "Index is empty");
  }
}

void task_l(
    Message *input_execute, GHashTable *data, char *argv[], GArray *cache_keys,
    int cached_size
) {
  if (input_execute->title[0] == '\0' || input_execute->authors[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -l <key_not_zero> <word>");
  } else {
    int key = atoi(input_execute->title);
    Message *temp = get_from_database(cache_keys, data, key, cached_size, 1);
    if (temp != NULL) {
      char str1[300];
      snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp->path);
      int count = count_lines_with_word_exec(input_execute->authors, str1);
      char logbuf[20];
      snprintf(logbuf, sizeof(logbuf), "%d", count);
      write(1, logbuf, strlen(logbuf));
      strcpy(input_execute->title, logbuf);
    } else if (key != 0)
      strcpy(input_execute->title, "Index is empty");
    else
      strcpy(input_execute->title, "Key is invalid");
    g_free(temp);
  }
}

void task_s(
    Message *input_execute, GHashTable *data, GArray *cache_keys, char *argv[],
    int *output_needed, int cache_size, int index
) {
  if (input_execute->title[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -s <word>");
  } else {
    GArray *numbers = g_array_new(FALSE, FALSE, sizeof(int));

    for (int i = 0; i < index; i++) {
      Message *temp = get_from_database(cache_keys, data, i, cache_size, 0);
      if (temp != NULL) {
        char str1[300];
        snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp->path);

        int count = count_lines_with_word_exec(input_execute->authors, str1);
        if (count > 0) {
          g_array_append_val(numbers, i);
        }
      }
      g_free(temp);
    }
    // open client fifo
    char client_fifo_name[50];
    sprintf(client_fifo_name, CLIENT "_%d", input_execute->pid);
    int fd_client = openFifo(client_fifo_name, O_WRONLY);

    // temporary answer to client
    char *mensagem_temp = garray_to_string(numbers);
    char *original_pointer = mensagem_temp;
    write(1, mensagem_temp, strlen(mensagem_temp));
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

char *garray_to_string(GArray *array) {
  // Calculate the length of the string we will need
  int len = 2;  // for the '[' and ']'
  for (guint i = 0; i < array->len; i++) {
    len += snprintf(
        NULL, 0, "%d", g_array_index(array, int, i)
    );  // Get the length of each integer as a string
    if (i < array->len - 1) {
      len += 2;  // Account for the comma and space between numbers
    }
  }

  // Allocate memory for the string
  char *result = (char *)malloc(len + 1);  // +1 for the null terminator
  if (!result) {
    return NULL;  // Return NULL if memory allocation fails
  }

  // Start the string with the opening bracket
  char *ptr = result;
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
