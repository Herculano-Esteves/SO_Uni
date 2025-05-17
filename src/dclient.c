#include "dclient.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"

int main(int argc, char* argv[]) {
  // check arguments size
  if (argc < 2 || argc > 6 || strlen(argv[1]) != 2 ||
      checkArgumentsLneght(argc, argv)) {
    write(1, "Size limit for arguments: 512\n", 31);
    write(1, "Usage: dclient -a <title> <authors> <year> <path>\n", 51);
    write(1, "Usage: dclient -s <key> <process_numbers_optional>\n", 52);
    write(1, "Usage: dclient -d <index>\n", 27);
    write(1, "Usage: dclient -c <index>\n", 27);
    write(1, "Exit: dclient -f\n", 18);
    _exit(1);
  }
  // state of the command
  CommandType state = STATE_NONE;
  // message to send initialization
  MessageToServer input = initMessage();

  if (strncmp(argv[1], "-f", 2) == 0) {
    input.type = COMMAND_F;
    input.state = STATE_CLOSE;
    if (argc > 2) {
      write(1, "Usage: dclient -f\n", 18);
      _exit(1);
    }
  } else if (strncmp(argv[1], "-a", 2) == 0) {
    input.type = COMMAND_A;
    if (argc != 6) {
      write(1, "Usage: dclient -a <title> <authors> <year> <path>\n", 51);
      _exit(1);
    }
  } else if (strncmp(argv[1], "-c", 2) == 0) {
    input.type = COMMAND_C;
    if (argc > 3) {
      write(1, "Usage: dclient -c <index>\n", 27);
      _exit(1);
    }
  } else if (strncmp(argv[1], "-d", 2) == 0) {
    input.type = COMMAND_D;
    if (argc > 3) {
      write(1, "Usage: dclient -d <index>\n", 27);
      _exit(1);
    }
  } else if (strncmp(argv[1], "-l", 2) == 0) {
    input.type = COMMAND_L;
    if (argc > 4) {
      write(1, "Usage: dclient -l <key_not_zero> <word>\n", 38);
      _exit(1);
    }
  } else if (strncmp(argv[1], "-s", 2) == 0) {
    input.type = COMMAND_S;
    if (argc < 3) {
      write(1, "Usage: dclient -s <word> <process_numbers_optional>\n", 52);
      _exit(1);
    }
    if (argc > 3 && atoi(argv[3]) == 0) {
      write(1, "Usage: dclient -s <word> <process_numbers_optional>\n", 52);
      _exit(1);
    }
    if (argc > 4) {
      write(1, "Usage: dclient -s <word> <process_numbers_optional>\n", 52);
      _exit(1);
    }
  } else {
    write(1, "Invalid command\n", 17);
    _exit(1);
  }

  // fill the message with the arguments
  state = input.type;
  if (argc > 2) {
    snprintf(input.title, sizeof(input.title), "%s", argv[2]);
    if (argc > 3) {
      snprintf(input.authors, sizeof(input.authors), "%s", argv[3]);
      if (argc > 4) {
        snprintf(input.year, sizeof(input.year), "%s", argv[4]);
        snprintf(input.path, sizeof(input.path), "%s", argv[5]);
      }
    }
  }

  // create fifo for client
  int pid = getpid();
  char client_fifo_name[50];
  sprintf(client_fifo_name, CLIENT "_%d", pid);
  input.pid = pid;
  if (createFifo(client_fifo_name) < 0) _exit(1);

  // fifo to send the message
  int server_fd = openFifo(SERVER_FIFO_PATH, O_WRONLY);
  if (server_fd < 0) {
    unlink(client_fifo_name);
    _exit(1);
  }

  // send message to server
  write(server_fd, &input, sizeof(MessageToServer));
  close(server_fd);

  // fifo to recieve the task
  int client_fd = openFifo(client_fifo_name, O_RDONLY);
  if (client_fd < 0) {
    unlink(client_fifo_name);
    _exit(1);
  }

  // message to recieve
  MessageToClient output = initMessageToClient();
  GArray* intarray = g_array_new(FALSE, FALSE, sizeof(int));
  int loop = 1;
  while (loop) {
    if (read(client_fd, &output, sizeof(MessageToClient)) > 0) {
      if (output.count != 0)
        g_array_append_vals(intarray, output.numbers, output.count);
      if (output.state == STATE_LAST) loop = 0;
    }
  }
  if (state == COMMAND_S) {
    char* buff = garray_to_string(intarray);
    write(1, buff, strlen(buff));
    write(1, "\n", 1);
    g_free(buff);

  } else {
    write(1, output.text, strlen(output.text));
    write(1, "\n", 1);
  }

  g_array_free(intarray, TRUE);

  if (unlink(client_fifo_name) < 0) {
    printf("Error unlinking fifo\n");
    return 1;
  }
  return 0;
}

int checkArgumentsLneght(int argc, char* argv[]) {
  if (argc >= 2 && strlen(argv[1]) > 2) return 1;  // command size
  if (argc >= 3 && (strlen(argv[2]) > 512 || strlen(argv[2]) == 0))
    return 1;  // third argument size
  if (argc == 6) {
    if (strlen(argv[2]) > 200) return 1;
    if (strlen(argv[3]) > 200 || strlen(argv[3]) == 0) return 1;
    if (strlen(argv[4]) > 4 || strlen(argv[4]) == 0) return 1;
    if (strlen(argv[5]) > 64 || strlen(argv[5]) == 0) return 1;
  }
  return 0;
}