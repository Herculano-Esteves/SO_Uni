#include "utils.h"


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/stat.h>

#include "cache.h"

int createFifo(const char *path) {
  int fd = mkfifo(path, 0644);

  if (fd < 0) {
    write(2, "Error creating fifo\n", 20);
    return -1;
  }

  return 0;
}

int openFifo(const char *path, const int mode) {
  int fd = open(path, mode);

  if (fd < 0) {
    write(2, "Error opening fifo\n", 19);
    return -1;
  }

  return fd;
}

Message initMessage(){
  Message msg = {
    .command = "",
    .title = "",
    .authors = "",
    .year = "",
    .path = "",
    .pid = 0,
    .state = STATE_NONE
  };
  return msg;
}

GArray* createQuery(){
  GArray *query = g_array_new(FALSE, FALSE, sizeof(Message));
  return query;
}

void addToQuery(GArray *query, Message input){
  g_array_append_val(query, input);
}

int removeFromQuery(GArray *query, int pid){
  for (guint i = 0; i < query->len; i++) {
      Message msg = g_array_index(query, Message, i);
      if (msg.pid == pid) {
          g_array_remove_index(query, i);
          return 0;
      }
  }
  return 1;
}

void clearQuery(GArray *query){
  g_array_free(query, TRUE);
  query = createQuery();
}

Message getFirstQuery(GArray *query){
  Message msg = g_array_index(query, Message, 0);
  g_array_remove_index(query, 0);
  return msg;
}

int count_lines_with_word_exec(const char *word, const char *filename) {
  int grep_to_wc[2];
  int wc_to_parent[2];

  pipe(grep_to_wc);     // pipe grep and wc
  pipe(wc_to_parent);   // pipe wc and parent

  pid_t pid1 = fork(); // grep
  if (pid1 == 0) {
      dup2(grep_to_wc[1], STDOUT_FILENO);
      close(grep_to_wc[0]);
      close(grep_to_wc[1]);

      close(wc_to_parent[0]);
      close(wc_to_parent[1]);

      execlp("grep", "grep", word, filename, NULL);
      perror("execlp grep");
      exit(1);
  }

  pid_t pid2 = fork(); // wc
  if (pid2 == 0) {
      dup2(grep_to_wc[0], STDIN_FILENO);
      dup2(wc_to_parent[1], STDOUT_FILENO);
      close(grep_to_wc[0]);
      close(grep_to_wc[1]);

      close(wc_to_parent[0]);
      close(wc_to_parent[1]);

      execlp("wc", "wc", "-l", NULL);
      perror("execlp wc");
      exit(1);
  }

  close(grep_to_wc[0]);
  close(grep_to_wc[1]);
  close(wc_to_parent[1]); // reads only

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

void print_CachePriority_garray(GArray *array) {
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