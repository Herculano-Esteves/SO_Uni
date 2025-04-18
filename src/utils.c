#include "utils.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>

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

void executeQueries(GArray *query, int answerToClient){
  while(query->len > 0){
    Message inputToWork = getFirstQuery(query);
    if(strncmp(inputToWork.command, "-f", 2) == 0) {
      inputToWork.state = STATE_CLOSE;
    } else {
      if(query->len == 0){
        inputToWork.state = STATE_DONE;
      } else inputToWork.state = STATE_DOING;
    }
    write(answerToClient, &inputToWork, sizeof(Message));
  }
}