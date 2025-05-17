#include "dserver.h"

#include <fcntl.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "execute.h"
#include "read.h"
#include "sys/wait.h"
#include "utils.h"

int main(int argc, char* argv[]) {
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

  int pid_read, pid_execute;

  int fds_read_server[2];
  pipe(fds_read_server);

  // Start reader process (dclient -> dserver/reader)
  pid_read = fork();
  if (pid_read == 0) {
    write(1, "Read was created\n", 18);
    // close unused pipe end
    close(fds_read_server[0]);
    readProgram(fds_read_server[1]);
    close(fds_read_server[1]);
    write(1, "Read is shutting down\n", 23);
    _exit(0);
  }

  int fds_execution_server[2];
  pipe(fds_execution_server);

  // Start database and execution prosses (dserver/parent -> dserver/database |
  // dserver/database -> dclient | dserver/database -> dserver/parent)
  pid_execute = fork();
  if (pid_execute == 0) {
    write(1, "Execute was created\n", 21);
    // close unused pipe end
    close(fds_read_server[0]);
    executeProgram(argv, fds_execution_server, fds_read_server[1]);
    close(fds_read_server[1]);
    close(fds_execution_server[1]);
    close(fds_execution_server[0]);
    write(1, "Execute is shutting down\n", 26);
    _exit(0);
  }

  // parent process (dserver/reader -> dserver/parent | dserver/parent ->
  // dserver/database | dserver/database -> dserver/parent) close unused pipe
  // end
  close(fds_read_server[1]);
  close(fds_execution_server[0]);

  int loop = 1;
  int query_control = 1;
  GArray* query = createQuery();
  // loop to recieve messages from reader and execute
  while (loop) {
    // INPUTS
    MessageToServer input = initMessage();
    if ((read(fds_read_server[0], &input, sizeof(MessageToServer))) > 0) {
      // state to close the server
      if (input.state == STATE_EMPTY_PROCESS_AND_CLOSE) {
        loop = 0;
      }
      // state to tell the server to send more requests to execute
      if (input.state == STATE_EMPTY_PROCESS) {
        query_control = 1;
      } else {
        // add to query
        addToQuery(query, input);
      }
    }

    // QUERIES
    if (query->len > 0 && query_control && loop) {
      query_control = 0;
      for (int i = 0; i < query->len; i++) {
        MessageToServer input_execute =
            g_array_index(query, MessageToServer, i);
        if (input_execute.state != STATE_CLOSE) {
          if (i + 1 < query->len)
            input_execute.state = STATE_MORE;
          else
            input_execute.state = STATE_LAST;
        }
        write(fds_execution_server[1], &input_execute, sizeof(MessageToServer));
      }
      clearQuery(query);
    }
  }

  freeQuery(query);

  close(fds_execution_server[1]);
  close(fds_read_server[0]);

  waitpid(pid_execute, NULL, 0);
  waitpid(pid_read, NULL, 0);

  write(1, "Dserver is shutting down\n", 26);
  return 0;
}
