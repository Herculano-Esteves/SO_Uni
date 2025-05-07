#include "utils.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "cache.h"

int createFifo(const char* path) {
  int fd = mkfifo(path, 0644);

  if (fd < 0) {
    write(2, "Error creating fifo\n", 20);
    return -1;
  }

  return 0;
}

int openFifo(const char* path, const int mode) {
  int fd = open(path, mode);

  if (fd < 0) {
    write(2, "Error opening fifo\n", 19);
    return -1;
  }

  return fd;
}

MessageToServer initMessage() {
  MessageToServer msg = {.command = "",
                         .title = "",
                         .authors = "",
                         .year = "",
                         .path = "",
                         .pid = 0,
                         .state = STATE_NONE};
  return msg;
}

MessageToClient initMessageToClient() {
  MessageToClient msg = {
      .command = "", .text = "", .numbers = {0}, .state = STATE_NONE};
  return msg;
}

GArray* createQuery() {
  GArray* query = g_array_new(FALSE, FALSE, sizeof(MessageToServer));
  return query;
}

void addToQuery(GArray* query, MessageToServer input) {
  g_array_append_val(query, input);
}

void clearQuery(GArray* query) { g_array_set_size(query, 0); }

void freeQuery(GArray* query) { g_array_free(query, TRUE); }

int count_lines_with_word_exec(const char* word, const char* filename) {
  int grep_to_wc[2];
  int wc_to_parent[2];

  pipe(grep_to_wc);    // pipe grep and wc
  pipe(wc_to_parent);  // pipe wc and parent

  pid_t pid1 = fork();  // grep
  if (pid1 == 0) {
    dup2(grep_to_wc[1], STDOUT_FILENO);
    close(grep_to_wc[0]);
    close(grep_to_wc[1]);

    close(wc_to_parent[0]);
    close(wc_to_parent[1]);

    execlp("grep", "grep", word, filename, NULL);
    perror("execlp grep");
    _exit(1);
  }

  pid_t pid2 = fork();  // wc
  if (pid2 == 0) {
    dup2(grep_to_wc[0], STDIN_FILENO);
    dup2(wc_to_parent[1], STDOUT_FILENO);
    close(grep_to_wc[0]);
    close(grep_to_wc[1]);

    close(wc_to_parent[0]);
    close(wc_to_parent[1]);

    execlp("wc", "wc", "-l", NULL);
    perror("execlp wc");
    _exit(1);
  }

  close(grep_to_wc[0]);
  close(grep_to_wc[1]);
  close(wc_to_parent[1]);  // reads only

  // reads output
  char buffer[10];
  int count = 0;
  if (read(wc_to_parent[0], buffer, sizeof(buffer)) > 0) {
    count = atoi(buffer);
  }

  close(wc_to_parent[0]);

  // wait childs
  waitpid(pid1, NULL, 0);
  waitpid(pid2, NULL, 0);

  return count;
}

void print_CachePriority_garray(GArray* array) {
  if (!array) {
    write(1, "Array is NULL\n", 14);
    return;
  }

  char buffer[64];

  snprintf(buffer, sizeof(buffer), "GArray contents (%d items): [", array->len);
  write(1, buffer, strlen(buffer));

  for (guint i = 0; i < array->len; i++) {
    CachePriority value = g_array_index(array, CachePriority, i);
    snprintf(buffer, sizeof(buffer), "%d", value.key);
    write(1, buffer, strlen(buffer));

    if (i < array->len - 1) {
      write(1, ", ", 2);
    }
  }

  write(1, "]\n", 2);
}

char* garray_to_string(GArray* array) {
  // Calculate the length of the string we will need
  int len = 2;  // for the '[' and ']'
  for (guint i = 0; i < array->len; i++) {
    len += snprintf(
        NULL, 0, "%d",
        g_array_index(array, int,
                      i));  // Get the length of each integer as a string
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

void print_query_len(int len) {
    gchar *msg = g_strdup_printf("query len = %d\n", len);
    write(1, msg, strlen(msg));
    g_free(msg);
}

