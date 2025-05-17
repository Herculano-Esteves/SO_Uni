#include "execute.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "cache.h"
#include "file.h"
#include "glib.h"
#include "sys/wait.h"

void executeProgram(char* argv[], int fds_execution_server[2],
                    int fds_read_server) {
  int cache_size = atoi(argv[2]);
  ServerCache server_cache = initServerCache();
  GHashTable* data = init_cache_hashtable();
  GArray* cache_keys = init_cache_keys(cache_size);

  load_server(&server_cache, cache_keys, cache_size);
  load_cache(cache_keys, data);

  int fd = open(PATH_TO_WRITE, O_RDWR | O_CREAT, 0644);
  close(fd);

  // update the index
  int index = server_cache.prevIndex;
  int loop = 1;
  int search_in_execution = 0;
  GArray* query = createQuery();
  // loop of execution
  while (loop || search_in_execution) {
    MessageToServer input = initMessage();
    // loop to recieve messages from parent
    input.state = STATE_MORE;
    while (input.state == STATE_MORE) {
      if ((read(fds_execution_server[0], &input, sizeof(MessageToServer))) >
          0) {
        if (input.state == STATE_CLOSE) loop = 0;
        // state when any search is finished
        if (input.state == STATE_SEARCH_END) {
          search_in_execution--;
        } else {
          addToQuery(query, input);
        }
      }
    }

    // loop to execute queries
    int i = 0;
    while (i < query->len) {
      // if outupt is made by the task or needed by the querie manager
      int output_needed = 1;
      // if the task was finished or skipped (when search_in_execution > 2
      // was_made will be 0)
      int was_made = 0;
      // request to execute
      MessageToServer input_execute = g_array_index(query, MessageToServer, i);
      // message to send to client
      MessageToClient new = initMessageToClient();

      if (input_execute.type == COMMAND_A) {
        task_a(&index, &input_execute, data, cache_keys, cache_size, argv[1]);
        strcpy(new.text, input_execute.title);
        was_made = 1;
      } else if (input_execute.type == COMMAND_C) {
        int found = task_c(&input_execute, data, cache_keys, cache_size);
        if (found) {
          snprintf(new.text, sizeof(new.text),
                   "Title: %s\nAuthors: %s\nYear: %s\nPath: %s",
                   input_execute.title, input_execute.authors,
                   input_execute.year, input_execute.path);
        } else
          strcpy(new.text, input_execute.title);
        was_made = 1;
      } else if (input_execute.type == COMMAND_D) {
        task_d(&input_execute, data, cache_keys);
        strcpy(new.text, input_execute.title);
        was_made = 1;
      } else if (input_execute.type == COMMAND_L) {
        output_needed = 0;
        if (search_in_execution < 3) {
          search_in_execution++;
          was_made = 1;

          if (fork() == 0) {
            g_array_free(query, TRUE);
            task_l(&input_execute, data, argv, cache_keys, cache_size);
            strcpy(new.text, input_execute.title);
            // open client fifo
            char client_fifo_name[50];
            sprintf(client_fifo_name, CLIENT "_%d", input_execute.pid);
            int fd_client = openFifo(client_fifo_name, O_WRONLY);

            new.state = STATE_LAST;
            write(fd_client, &new, sizeof(MessageToClient));

            close(fd_client);

            MessageToServer send = initMessage();
            send.state = STATE_SEARCH_END;
            write(fds_execution_server[1], &send, sizeof(MessageToServer));

            _exit(0);
          }
        }
      } else if (input_execute.type == COMMAND_S) {
        output_needed = 0;

        if (search_in_execution < 3) {
          search_in_execution++;
          was_made = 1;
          if (fork() == 0) {
            g_array_free(query, TRUE);
            task_s(&input_execute, data, cache_keys, argv, &output_needed,
                   cache_size, index);
            MessageToServer send = initMessage();
            send.state = STATE_SEARCH_END;
            write(fds_execution_server[1], &send, sizeof(MessageToServer));
            _exit(0);
          }
        }
      } else if (input_execute.type == COMMAND_F) {
        strcpy(new.text, "Server is shutting down");
        was_made = 1;
      }
      if (output_needed) {
        // open client fifo
        char client_fifo_name[50];
        sprintf(client_fifo_name, CLIENT "_%d", input_execute.pid);
        int fd_client = openFifo(client_fifo_name, O_WRONLY);

        new.state = STATE_LAST;
        write(fd_client, &new, sizeof(MessageToClient));

        close(fd_client);
      }
      // control of garray index
      if (was_made) {
        query = g_array_remove_index(query, i);
      } else
        i++;
    }

    // communication with the parent to inform if the execute query is empty or
    // requested to close
    MessageToServer input_empty = initMessage();
    if (loop) {
      input_empty.state = STATE_EMPTY_PROCESS;
      write(fds_read_server, &input_empty, sizeof(MessageToServer));
    } else if (loop == 0 && search_in_execution == 0) {
      input_empty.state = STATE_EMPTY_PROCESS_AND_CLOSE;
      write(fds_read_server, &input_empty, sizeof(MessageToServer));
    }
  }

  // free memory
  g_array_free(query, TRUE);
  server_cache.prevIndex = index;
  server_cache.prevCacheSize = cache_keys->len;
  sort_cache_by_timestamp(cache_keys);
  save_server(&server_cache, cache_keys);
  g_hash_table_destroy(data);
  g_array_free(cache_keys, TRUE);
}

void task_a(int* index, MessageToServer* input_execute, GHashTable* data,
            GArray* cache_keys, int cache_size, char* path_files) {
  char str1[300];
  snprintf(str1, sizeof(str1), "%s/%s", path_files, input_execute->path);
  int fd = open(str1, O_RDONLY);
  if (fd != -1) {
    close(fd);
    MetaInfo new_msg = initMetaInfo();
    fill_metainfo(&new_msg, *index, input_execute->title,
                  input_execute->authors, input_execute->year,
                  input_execute->path);
    int new_pos =
        insert_in_cache(cache_keys, data, new_msg, index, cache_size, 1);

    char logbuf[25];
    snprintf(logbuf, sizeof(logbuf), "Document %d indexed", new_pos);
    strcpy(input_execute->title, logbuf);
  } else {
    char logbuf[65 + 40];
    snprintf(logbuf, sizeof(logbuf), "Document with path \'%s\' does not exist",
             input_execute->path);
    strcpy(input_execute->title, logbuf);
  }
}

int task_c(MessageToServer* input_execute, GHashTable* data, GArray* cache_keys,
           int cached_size) {
  if (input_execute->title[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -c <key>");
    return 0;
  } else {
    int key = atoi(input_execute->title);
    MetaInfo temp = get_from_database(cache_keys, data, key, cached_size, 1);
    if (temp.index != -1) {
      strcpy(input_execute->title, temp.title);
      strcpy(input_execute->authors, temp.authors);
      strcpy(input_execute->year, temp.year);
      strcpy(input_execute->path, temp.path);
      return 1;
    } else {
      strcpy(input_execute->title, "Index is empty");
      return 0;
    }
  }
}

void task_d(MessageToServer* input_execute, GHashTable* data,
            GArray* cache_keys) {
  if (input_execute->title[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -d <key>");
  } else {
    int key = atoi(input_execute->title);
    if (remove_permanently_from_database(PATH_TO_WRITE, cache_keys, data,
                                         key)) {
      char logbuf[28];
      snprintf(logbuf, sizeof(logbuf), "Index entry %d deleted", key);
      strcpy(input_execute->title, logbuf);
    } else
      strcpy(input_execute->title, "Index is empty");
  }
}

void task_l(MessageToServer* input_execute, GHashTable* data, char* argv[],
            GArray* cache_keys, int cached_size) {
  if (input_execute->title[0] == '\0' || input_execute->authors[0] == '\0') {
    strcpy(input_execute->title, "Usage: dclient -l <key_not_zero> <word>");
  } else {
    int key = atoi(input_execute->title);
    MetaInfo temp = get_from_database(cache_keys, data, key, cached_size, 1);
    if (temp.index != -1) {
      char str1[300];
      snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp.path);
      int count = count_lines_with_word_exec(input_execute->authors, str1);
      char logbuf[20];
      snprintf(logbuf, sizeof(logbuf), "%d", count);
      strcpy(input_execute->title, logbuf);
    } else if (key != 0)
      strcpy(input_execute->title, "Index is empty");
    else
      strcpy(input_execute->title, "Key is invalid");
  }
}

void task_s(MessageToServer* input_execute, GHashTable* data,
            GArray* cache_keys, char* argv[], int* output_needed,
            int cache_size, int index) {
  if (input_execute->title[0] == '\0') {
    strcpy(input_execute->title,
           "Usage: dclient -s <word> <n_processes_optional>");
  } else {
    GArray* numbers = g_array_new(FALSE, FALSE, sizeof(int));

    int processes = atoi(input_execute->authors);
    if (processes > index - 1) processes = index - 1;
    int processes_wait = processes;

    if (processes > 1) {
      write(1, "FIZ FORKS\n", 11);

      int indexes_per_fork = index / processes_wait;
      int start_index = 0;
      int end_index = 0;

      while (processes > 1) {
        start_index = end_index + 1;
        end_index = end_index + indexes_per_fork;

        if (fork() == 0) {
          for (int i = start_index; i <= end_index; i++) {
            MetaInfo temp =
                get_from_database(cache_keys, data, i, cache_size, 0);
            if (temp.index != -1) {
              char str1[300];
              snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp.path);

              int count =
                  count_lines_with_word_exec(input_execute->title, str1);
              if (count > 0) {
                g_array_append_val(numbers, i);
              }
            }
          }
          // open client fifo
          char client_fifo_name[50];
          sprintf(client_fifo_name, CLIENT "_%d", input_execute->pid);
          int fd_client = openFifo(client_fifo_name, O_WRONLY);

          int total = numbers->len;
          int sent = 0;

          while (sent < total) {
            MessageToClient msg;
            memset(&msg, 0, sizeof(MessageToClient));  // Clear structure

            msg.count = (total - sent) > 300 ? 300 : (total - sent);

            for (int i = 0; i < msg.count; ++i) {
              msg.numbers[i] = g_array_index(numbers, int, sent + i);
            }

            msg.state = STATE_MORE;

            // send msg to client here
            write(fd_client, &msg, sizeof(MessageToClient));

            sent += msg.count;
          }

          close(fd_client);

          _exit(1);
        }
        processes--;
      }

      start_index = end_index + 1;
      end_index = index - 1;

      for (int i = start_index; i <= end_index; i++) {
        MetaInfo temp = get_from_database(cache_keys, data, i, cache_size, 0);
        if (temp.index != -1) {
          char str1[300];
          snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp.path);

          int count = count_lines_with_word_exec(input_execute->title, str1);
          if (count > 0) {
            g_array_append_val(numbers, i);
          }
        }
      }
      // open client fifo
      char client_fifo_name[50];
      sprintf(client_fifo_name, CLIENT "_%d", input_execute->pid);

      int fd_client = openFifo(client_fifo_name, O_WRONLY);

      int total = numbers->len;
      int sent = 0;

      if (total == 0) {
        while (processes_wait > 1) {
          wait(NULL);
          processes_wait--;
        }
        MessageToClient msg = initMessageToClient();
        msg.state = STATE_LAST;
        write(fd_client, &msg, sizeof(MessageToClient));
        return;
      } else {
        while (sent < total) {
          MessageToClient msg;
          memset(&msg, 0, sizeof(MessageToClient));  // Clear structure

          msg.count = (total - sent) > 300 ? 300 : (total - sent);

          for (int i = 0; i < msg.count; ++i) {
            msg.numbers[i] = g_array_index(numbers, int, sent + i);
          }

          if (sent + msg.count < total) {
            msg.state = STATE_MORE;
          } else {
            while (processes_wait > 1) {
              wait(NULL);
              processes_wait--;
            }
            msg.state = STATE_LAST;
          }

          // send msg to client here
          write(fd_client, &msg, sizeof(MessageToClient));

          sent += msg.count;
        }
      }

      close(fd_client);

    } else {
      write(1, "NAO FIZ FORKS\n", 15);

      for (int i = 1; i < index; i++) {
        MetaInfo temp = get_from_database(cache_keys, data, i, cache_size, 0);
        if (temp.index != -1) {
          char str1[300];
          snprintf(str1, sizeof(str1), "%s/%s", argv[1], temp.path);

          int count = count_lines_with_word_exec(input_execute->title, str1);
          if (count > 0) {
            g_array_append_val(numbers, i);
          }
        }
      }
      // open client fifo
      char client_fifo_name[50];
      sprintf(client_fifo_name, CLIENT "_%d", input_execute->pid);

      int fd_client = openFifo(client_fifo_name, O_WRONLY);

      int total = numbers->len;
      int sent = 0;

      if (total == 0) {
        MessageToClient msg = initMessageToClient();
        msg.state = STATE_LAST;
        write(fd_client, &msg, sizeof(MessageToClient));
        return;
      }

      while (sent < total) {
        MessageToClient msg;
        memset(&msg, 0, sizeof(MessageToClient));  // Clear structure

        msg.count = (total - sent) > 300 ? 300 : (total - sent);

        for (int i = 0; i < msg.count; ++i) {
          msg.numbers[i] = g_array_index(numbers, int, sent + i);
        }

        msg.state = (sent + msg.count < total) ? STATE_MORE : STATE_LAST;

        // send msg to client here
        write(fd_client, &msg, sizeof(MessageToClient));

        sent += msg.count;
      }

      close(fd_client);
    }
    g_array_free(numbers, TRUE);
  }
}
